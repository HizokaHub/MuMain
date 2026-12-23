#include "stdafx.h"
#include "World/MuNormal/GroundFire.h"

#include "Render/Core/ImmediateRenderer.h" // IR::Begin / Vertex3fv
#include "Render/Effects/ZzzEffect.h"      // CreateParticle
#include "Render/Terrain/ZzzLodTerrain.h"  // RequestTerrainHeight
#include "Render/Textures/ZzzOpenglUtil.h" // BindTexture, Enable/DisableAlphaBlend, rand_fps_check
#include "Engine/Object/ZzzCharacter.h"    // Hero
#include "World/MapInfra/MapManager.h"     // gMapManager
#include "World/GameMaps/GMHellas.h"        // IsWaterTerrain

#include <cmath>
#include <vector>

extern double WorldTime;

namespace World::MuNormal::GroundFire
{

namespace
{
    constexpr int HEADER_LENGTH = 5;
    constexpr int PATCH_LENGTH = 4;

    // The server sends the patches every second; without news for this long they are dropped.
    constexpr double EXPIRE_MS = 3000.0;

    // Patches further than this from the hero are not drawn (in world units, a tile has 100).
    constexpr float DRAW_RANGE = 3200.f;

    constexpr float GROUND_OFFSET = 6.f;      // a little above the floor, so it doesn't flicker into it
    constexpr float TEXTURE_CENTRE = 0.5f;    // the glow texture is sampled at its middle: a flat bright colour
    // The marks are blended over the floor (not added to it): added light hardly shows on snow or sand.
    struct Rgb
    {
        float red;
        float green;
        float blue;
    };

    constexpr Rgb WARNING_COLOR = { 1.00f, 0.62f, 0.00f };   // announcement: amber
    constexpr Rgb BURNING_COLOR = { 1.00f, 0.16f, 0.00f };   // fire and hits: red
    constexpr Rgb WATER_COLOR = { 0.05f, 0.45f, 1.00f };     // the hit of a burst or a ring of ice: blue
    constexpr Rgb POISON_COLOR = { 0.30f, 0.90f, 0.05f };    // the pools of Selupan: green
    constexpr float WARNING_ALPHA = 0.40f;
    constexpr float HIT_ALPHA = 0.50f;
    constexpr float EDGE_ALPHA = 0.95f;
    constexpr float EDGE_WIDTH = 9.f;                        // world units, a tile has 100
    constexpr int MAP_SIZE = 256;
    constexpr int FLAG_BURNING = 1;
    constexpr int FLAG_WATER = 2;
    constexpr int FLAG_POISON = 4;        // the pools of Selupan

    constexpr float PULSE_BASE = 0.8f;
    constexpr float PULSE_AMOUNT = 0.2f;
    constexpr double BURNING_PULSE_SPEED = 0.004;  // radians per millisecond
    constexpr double WARNING_PULSE_SPEED = 0.018;  // the announcement blinks fast
    constexpr int FLAME_EVERY_FRAMES = 3;          // on average one flame per patch this often
    constexpr float FLAME_SCALE = 1.1f;

    struct Patch
    {
        int x;
        int y;
        int radius;
        bool burning;
        bool water;
        bool poison;
    };

    std::vector<Patch> s_patches;
    double s_lastReceivedMs = 0.0;
    int s_world = -1;

    bool IsNear(const Patch& patch)
    {
        const float x = (static_cast<float>(patch.x) + 0.5f) * TERRAIN_SCALE;
        const float y = (static_cast<float>(patch.y) + 0.5f) * TERRAIN_SCALE;
        return std::hypot(Hero->Object.Position[0] - x, Hero->Object.Position[1] - y) <= DRAW_RANGE;
    }

    // One look of the marks: the tiles of it are drawn once, however many squares of the server overlap on them.
    enum class Kind
    {
        Warning,
        Burning,
        Water,
        Poison,
        PoisonWarning,
        Count,
    };

    Kind KindOf(const Patch& patch)
    {
        if (patch.poison)
            return patch.burning ? Kind::Poison : Kind::PoisonWarning;
        if (!patch.burning)
            return Kind::Warning;
        return patch.water ? Kind::Water : Kind::Burning;
    }

    void Vertex(float x, float y, const Rgb& color, float alpha)
    {
        const float position[3] = { x, y, RequestTerrainHeight(x, y) + GROUND_OFFSET };
        IR::TexCoord2f(TEXTURE_CENTRE, TEXTURE_CENTRE);
        IR::Color4f(color.red, color.green, color.blue, alpha);
        IR::Vertex3fv(position);
    }

    void Quad(float left, float bottom, float right, float top, const Rgb& color, float alpha)
    {
        IR::Begin(GL_QUADS);
        Vertex(left, bottom, color, alpha);
        Vertex(right, bottom, color, alpha);
        Vertex(right, top, color, alpha);
        Vertex(left, top, color, alpha);
        IR::End();
    }

    void RenderKind(Kind kind, const std::vector<bool>& tiles, const std::vector<int>& used)
    {
        const bool isWarning = kind == Kind::Warning || kind == Kind::PoisonWarning;
        const Rgb color = kind == Kind::Water ? WATER_COLOR
            : kind == Kind::Burning ? BURNING_COLOR
            : (kind == Kind::Poison || kind == Kind::PoisonWarning) ? POISON_COLOR
            : WARNING_COLOR;
        const double speed = isWarning ? WARNING_PULSE_SPEED : BURNING_PULSE_SPEED;
        const float pulse = PULSE_BASE + PULSE_AMOUNT * static_cast<float>(std::sin(WorldTime * speed));
        const float fill = (isWarning ? WARNING_ALPHA : HIT_ALPHA) * pulse;
        const float edge = EDGE_ALPHA * pulse;
        const auto isMarked = [&tiles](int x, int y)
        {
            return x >= 0 && y >= 0 && x < MAP_SIZE && y < MAP_SIZE && tiles[y * MAP_SIZE + x];
        };

        for (const int index : used)
        {
            const int x = index % MAP_SIZE;
            const int y = index / MAP_SIZE;
            const float left = static_cast<float>(x) * TERRAIN_SCALE;
            const float bottom = static_cast<float>(y) * TERRAIN_SCALE;
            const float right = left + TERRAIN_SCALE;
            const float top = bottom + TERRAIN_SCALE;
            Quad(left, bottom, right, top, color, fill);

            // A frame around the whole area: only on the sides without a marked neighbor.
            if (!isMarked(x - 1, y))
                Quad(left, bottom, left + EDGE_WIDTH, top, color, edge);
            if (!isMarked(x + 1, y))
                Quad(right - EDGE_WIDTH, bottom, right, top, color, edge);
            if (!isMarked(x, y - 1))
                Quad(left, bottom, right, bottom + EDGE_WIDTH, color, edge);
            if (!isMarked(x, y + 1))
                Quad(left, top - EDGE_WIDTH, right, top, color, edge);
        }
    }

    void RenderPatches()
    {
        static std::vector<bool> s_tiles(MAP_SIZE * MAP_SIZE, false);
        static std::vector<int> s_used;
        for (int kind = 0; kind < static_cast<int>(Kind::Count); ++kind)
        {
            s_used.clear();
            for (const Patch& patch : s_patches)
            {
                if (static_cast<int>(KindOf(patch)) != kind || !IsNear(patch))
                    continue;
                for (int x = patch.x - patch.radius; x <= patch.x + patch.radius; ++x)
                {
                    for (int y = patch.y - patch.radius; y <= patch.y + patch.radius; ++y)
                    {
                        if (x < 0 || y < 0 || x >= MAP_SIZE || y >= MAP_SIZE || s_tiles[y * MAP_SIZE + x])
                            continue;
                        s_tiles[y * MAP_SIZE + x] = true;
                        s_used.push_back(y * MAP_SIZE + x);
                    }
                }
            }

            RenderKind(static_cast<Kind>(kind), s_tiles, s_used);
            for (const int index : s_used)
                s_tiles[index] = false;
        }
    }

    void SpawnFlame(const Patch& patch)
    {
        const int size = static_cast<int>((patch.radius * 2 + 1) * TERRAIN_SCALE);
        vec3_t position;
        position[0] = static_cast<float>(patch.x - patch.radius) * TERRAIN_SCALE + static_cast<float>(rand() % size);
        position[1] = static_cast<float>(patch.y - patch.radius) * TERRAIN_SCALE + static_cast<float>(rand() % size);
        position[2] = RequestTerrainHeight(position[0], position[1]);
        vec3_t angle = { 0.f, 0.f, 0.f };
        vec3_t light = { 1.f, 1.f, 1.f };
        CreateParticle(BITMAP_FIRE, position, angle, light, 0, FLAME_SCALE);
    }
}

void Receive(const unsigned char* ReceiveBuffer)
{
    const int length = ReceiveBuffer[1];
    if (length < HEADER_LENGTH)
        return;

    const int count = ReceiveBuffer[4];
    if (length < HEADER_LENGTH + count * PATCH_LENGTH)
        return;

    s_patches.clear();
    for (int i = 0; i < count; ++i)
    {
        const unsigned char* data = ReceiveBuffer + HEADER_LENGTH + i * PATCH_LENGTH;
        s_patches.push_back({ data[0], data[1], data[2], (data[3] & FLAG_BURNING) != 0, (data[3] & FLAG_WATER) != 0, (data[3] & FLAG_POISON) != 0 });
    }

    s_lastReceivedMs = WorldTime;
    s_world = gMapManager.WorldActive;
}

void Update()
{
    if (s_patches.empty())
        return;

    if (gMapManager.WorldActive != s_world || WorldTime - s_lastReceivedMs > EXPIRE_MS)
    {
        s_patches.clear();
        return;
    }

    for (const Patch& patch : s_patches)
    {
        if (patch.burning && !patch.water && !patch.poison && IsNear(patch) && rand_fps_check(FLAME_EVERY_FRAMES))
            SpawnFlame(patch);
    }
}

void Render()
{
    if (s_patches.empty())
        return;

    EnableAlphaTest(false);
    // On the water maps (Atlans, Kalima) the water is drawn before and would hide the marks on the floor.
    const bool isUnderWater = IsWaterTerrain();
    if (isUnderWater)
        DisableDepthTest();
    DisableCullFace();
    DisableDepthMask();
    BindTexture(BITMAP_LIGHT);
    RenderPatches();
    EnableDepthMask();
    EnableCullFace();
    if (isUnderWater)
        EnableDepthTest();
    DisableAlphaBlend();
}

}
