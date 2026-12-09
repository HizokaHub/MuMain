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

    // The ground spot: how dark at its centre and how wide (in tiles) for a character of scale 1.
    constexpr float BLOB_STRENGTH = 1.0f;
    constexpr float BLOB_TILES = 1.3f;

    struct Candidate
    {
        int index;
        float distance2;
    };

    bool s_enabled = true;
    int s_level = 0;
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
        if (count >= MINIMAL_ENTER || (s_level == 2 && count > MINIMAL_LEAVE))
            return 2;
        if (count >= REDUCED_ENTER || (s_level >= 1 && count > REDUCED_LEAVE))
            return 1;
        return 0;
    }

    Tier TierForRank(int rank)
    {
        if (s_level == 0 || rank < FULL_NEAREST)
            return Tier::Full;
        if (s_level == 1 || rank < REDUCED_NEAREST)
            return Tier::Reduced;
        return Tier::Minimal;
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
    s_level = active ? LevelFor(s_playerCount) : 0;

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

int Level()
{
    return s_level;
}

int PlayerCount()
{
    return s_playerCount;
}

}
