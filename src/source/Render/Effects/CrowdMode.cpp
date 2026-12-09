#include "stdafx.h"
#include "Render/Effects/CrowdMode.h"

#include "Camera/CameraManager.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInterface.h"     // SelectedCharacter
#include "World/MapInfra/MapManager.h"      // gMapManager, WD_200_MOBA_ARENA
#include "Render/Terrain/ZzzLodTerrain.h"   // RenderTerrainAlphaBitmap
#include "Render/Textures/ZzzOpenglUtil.h"   // EnableAlphaBlendMinus
#include "World/Moba/MobaFog.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <vector>

extern EGameScene SceneFlag;

namespace Render::Effects::CrowdMode
{

namespace
{
    // Players on screen (without the hero) from which the mode starts, and below which it stops: the gap avoids flicker.
    constexpr int REDUCED_ENTER = 13;
    constexpr int REDUCED_LEAVE = 10;
    constexpr int MINIMAL_ENTER = 25;
    constexpr int MINIMAL_LEAVE = 20;

    // The nearest players to the focus that stay complete, and the nearest ones that are not minimal.
    constexpr int FULL_NEAREST = 8;
    constexpr int REDUCED_NEAREST = 16;

    // A player that was complete keeps its place unless another one is clearly nearer (distance scaled by this).
    constexpr float KEEP_FULL_BIAS = 0.75f;

    // Frame cost pressure: the player count alone does not know how fast the machine is, so the measured cost of the frame can lift the level
    // above what the count asks for. The cost is the work of the frame (start of the scene to just before the present), or the whole interval
    // between presents when that is clearly longer (the present waited for the graphics card): never the plain wait for the vertical sync.
    constexpr double BUDGET_MS = 1000.0 / 60.0;
    constexpr double RAISE_ABOVE_MS = 0.90 * BUDGET_MS;     // sustained above this: one level more
    constexpr double LOWER_BELOW_MS = 0.72 * BUDGET_MS;     // sustained below this: one level less (a lowering that comes back is penalised below)
    constexpr double INTERVAL_SLACK = 1.15;                 // the interval counts only when it is this much over the budget
    constexpr double SMOOTHING_MS = 700.0;                  // time constant of the smoothed cost
    constexpr double RAISE_AFTER_MS = 1200.0;
    constexpr double LOWER_AFTER_MS = 6000.0;
    constexpr double LOWER_EXTRA_MS = 12000.0;              // added to the wait each time a lowering had to be undone
    constexpr double UNDO_WINDOW_MS = 15000.0;              // a raise this soon after a lowering counts as undoing it
    constexpr double MAX_FRAME_MS = 250.0;                  // longer frames (loading, window moved) are not counted
    constexpr int MAX_LEVEL = 3;

    // Players that stay complete / that are not minimal at each level (index = level).
    constexpr int FULL_BY_LEVEL[MAX_LEVEL + 1] = { 1000, 8, 8, 4 };
    constexpr int REDUCED_BY_LEVEL[MAX_LEVEL + 1] = { 1000, 1000, 16, 8 };

    // The ground spot: how dark at its centre and how wide (in tiles) for a character of scale 1.
    constexpr float BLOB_STRENGTH = 1.0f;
    constexpr float BLOB_TILES = 1.3f;

    struct Candidate
    {
        int index;
        float distance2;
    };

    using Clock = std::chrono::steady_clock;

    bool s_enabled = true;
    int s_level = 0;
    int s_countLevel = 0;       // what the player count asks for (with its hysteresis)
    int s_floor = 0;            // the level the frame cost asks for
    double s_costMs = 0.0;      // smoothed cost of the frame
    double s_overMs = 0.0;      // how long the cost has stayed above RAISE_ABOVE_MS
    double s_underMs = 0.0;     // how long it has stayed below LOWER_BELOW_MS
    double s_lowerWaitMs = LOWER_AFTER_MS;
    double s_sinceLowerMs = 1e9;
    bool s_haveClock = false;
    Clock::time_point s_frameStart;
    Clock::time_point s_lastPresent;
    double s_workMs = 0.0;
    int s_playerCount = 0;
    Tier s_current = Tier::Full;
    std::array<unsigned char, MAX_CHARACTERS_CLIENT> s_tier{};
    std::vector<Candidate> s_candidates;

    bool IsDrawnPlayer(const CHARACTER& c)
    {
        const OBJECT& o = c.Object;
        // Only players: monsters, NPCs and minions have no equipment worth reducing.
        if (&c == Hero || !o.Live || !o.Visible || o.Type != MODEL_PLAYER || o.Kind != KIND_PLAYER)
            return false;

        // MOBA arena: hidden by the fog of war, it is not drawn, so it does not count.
        if (gMapManager.WorldActive != WD_200_MOBA_ARENA)
            return true;
        return !World::Moba::Fog::HidesCharacter(c.MobaTeam, static_cast<int>(o.Position[0] / TERRAIN_SCALE),
            static_cast<int>(o.Position[1] / TERRAIN_SCALE));
    }

    int LevelFor(int count)
    {
        if (count >= MINIMAL_ENTER || (s_countLevel == 2 && count > MINIMAL_LEAVE))
            return 2;
        if (count >= REDUCED_ENTER || (s_countLevel >= 1 && count > REDUCED_LEAVE))
            return 1;
        return 0;
    }

    Tier TierForRank(int rank)
    {
        if (s_level == 0 || rank < FULL_BY_LEVEL[s_level])
            return Tier::Full;
        if (rank < REDUCED_BY_LEVEL[s_level])
            return Tier::Reduced;
        return Tier::Minimal;
    }

    // Whether going from this level to the next one changes the tier of at least one of the players on screen.
    bool RaisingChangesSomeone(int level, int count)
    {
        const int next = level + 1;
        return (FULL_BY_LEVEL[next] < FULL_BY_LEVEL[level] && count > FULL_BY_LEVEL[next])
            || (REDUCED_BY_LEVEL[next] < REDUCED_BY_LEVEL[level] && count > REDUCED_BY_LEVEL[next]);
    }

    // Moves the level the cost asks for (s_floor) from the smoothed cost; called once per frame with the frame's duration.
    void UpdatePressure(double frameMs)
    {
        s_sinceLowerMs += frameMs;
        const int floorBefore = s_floor;

        // Nothing to gain when every player is already complete at this level: the cost is not the players' and waiting would only wind it up.
        const bool canRaise = s_level < MAX_LEVEL && RaisingChangesSomeone(s_level, s_playerCount);
        if (s_playerCount <= FULL_BY_LEVEL[1])
        {
            if (s_floor != 0)
                g_ErrorReport.Write(L"[CrowdMode] cost level %d -> 0 (%d players)\r\n", s_floor, s_playerCount);
            s_floor = 0;
            s_overMs = s_underMs = 0.0;
            return;
        }

        if (s_costMs > RAISE_ABOVE_MS && canRaise)
        {
            s_underMs = 0.0;
            s_overMs += frameMs;
            if (s_overMs >= RAISE_AFTER_MS)
            {
                // Raising soon after a lowering means the lowering was too much: wait longer before the next one.
                if (s_sinceLowerMs < UNDO_WINDOW_MS)
                    s_lowerWaitMs += LOWER_EXTRA_MS;
                s_floor = s_level + 1;
                s_overMs = 0.0;
            }
        }
        else if (s_costMs < LOWER_BELOW_MS && s_floor > s_countLevel)
        {
            s_overMs = 0.0;
            s_underMs += frameMs;
            if (s_underMs >= s_lowerWaitMs)
            {
                s_floor = std::max(s_floor - 1, s_countLevel);
                s_underMs = 0.0;
                s_sinceLowerMs = 0.0;
            }
        }
        else
        {
            s_overMs = 0.0;
            s_underMs = 0.0;
        }

        if (s_floor <= s_countLevel)
            s_floor = 0;

        if (s_floor != floorBefore)
            g_ErrorReport.Write(L"[CrowdMode] cost level %d -> %d (cost %.1f ms, %d players, count level %d)\r\n", floorBefore, s_floor, s_costMs,
                s_playerCount, s_countLevel);
    }
}

void SetEnabled(bool enabled)
{
    s_enabled = enabled;
}

bool Enabled()
{
    return s_enabled;
}

void BeginFrame()
{
    s_candidates.clear();
    const bool active = s_enabled && SceneFlag == MAIN_SCENE && Hero != nullptr;

    if (active)
    {
        // The view may be away from the hero (free MOBA camera): who is near is measured from where the camera looks.
        vec3_t viewOffset;
        CameraManager::Instance().GetViewOffsetFromHero(viewOffset);
        const float focusX = Hero->Object.Position[0] + viewOffset[0];
        const float focusY = Hero->Object.Position[1] + viewOffset[1];

        for (int i = 0; i < MAX_CHARACTERS_CLIENT; ++i)
        {
            const CHARACTER& c = CharactersClient[i];
            if (!IsDrawnPlayer(c))
                continue;

            const float dx = c.Object.Position[0] - focusX;
            const float dy = c.Object.Position[1] - focusY;
            float distance2 = dx * dx + dy * dy;
            if (static_cast<Tier>(s_tier[i]) == Tier::Full)
                distance2 *= KEEP_FULL_BIAS * KEEP_FULL_BIAS;
            s_candidates.push_back({ i, distance2 });
        }
    }

    s_playerCount = static_cast<int>(s_candidates.size());
    s_countLevel = active ? LevelFor(s_playerCount) : 0;
    if (!active)
        s_floor = 0;
    s_level = std::max(s_countLevel, s_floor);

    s_tier.fill(static_cast<unsigned char>(Tier::Full));
    if (s_level == 0)
        return;

    std::sort(s_candidates.begin(), s_candidates.end(),
        [](const Candidate& a, const Candidate& b) { return a.distance2 < b.distance2; });
    for (int rank = 0; rank < static_cast<int>(s_candidates.size()); ++rank)
        s_tier[s_candidates[rank].index] = static_cast<unsigned char>(TierForRank(rank));

    // What the player points at or has as target is always complete.
    if (SelectedCharacter >= 0 && SelectedCharacter < MAX_CHARACTERS_CLIENT)
        s_tier[SelectedCharacter] = static_cast<unsigned char>(Tier::Full);
    for (const Candidate& candidate : s_candidates)
    {
        if (CharactersClient[candidate.index].Key == Hero->TargetCharacter)
            s_tier[candidate.index] = static_cast<unsigned char>(Tier::Full);
    }
}

Tier TierOf(const CHARACTER* character)
{
    if (character == nullptr || CharactersClient == nullptr || character < CharactersClient
        || character >= CharactersClient + MAX_CHARACTERS_CLIENT)
        return Tier::Full;

    return static_cast<Tier>(s_tier[character - CharactersClient]);
}

Tier Current()
{
    return s_current;
}

void SetCurrent(Tier tier)
{
    s_current = tier;
}

void RenderBlobShadow(const CHARACTER* character)
{
    if (character == nullptr)
        return;

    // Same strength as the planar shadow (50 % black), following the character's own transparency; one decal about the size of its footprint.
    const OBJECT& o = character->Object;
    const float strength = BLOB_STRENGTH * std::clamp(o.Alpha, 0.f, 1.f);
    if (strength <= 0.01f)
        return;

    vec3_t darkness = { strength, strength, strength };
    EnableAlphaBlendMinus();
    RenderTerrainAlphaBitmap(BITMAP_LIGHT, o.Position[0], o.Position[1], BLOB_TILES * o.Scale, BLOB_TILES * o.Scale, darkness);
    DisableAlphaBlend();
}

void MarkFrameStart()
{
    s_frameStart = Clock::now();
}

void MarkBeforePresent()
{
    s_workMs = std::chrono::duration<double, std::milli>(Clock::now() - s_frameStart).count();
}

void MarkAfterPresent()
{
    const Clock::time_point now = Clock::now();
    const double intervalMs = std::chrono::duration<double, std::milli>(now - s_lastPresent).count();
    const bool measurable = s_haveClock && intervalMs > 0.0 && intervalMs <= MAX_FRAME_MS && s_workMs <= MAX_FRAME_MS;
    s_lastPresent = now;
    s_haveClock = true;
    if (!measurable || !s_enabled || SceneFlag != MAIN_SCENE)
        return;

    const double cost = intervalMs > BUDGET_MS * INTERVAL_SLACK ? intervalMs : s_workMs;
    const double alpha = 1.0 - std::exp(-intervalMs / SMOOTHING_MS);
    s_costMs += (cost - s_costMs) * alpha;
    UpdatePressure(intervalMs);
}

int Level()
{
    return s_level;
}

int CountLevel()
{
    return s_countLevel;
}

double CostMs()
{
    return s_costMs;
}

int PlayerCount()
{
    return s_playerCount;
}

}
