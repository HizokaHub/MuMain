#include "stdafx.h"
#include "World/MuNormal/GroundFire.h"

#include "Render/Core/ImmediateRenderer.h" // IR::Begin / Vertex3fv
#include "Render/Effects/ZzzEffect.h"      // CreateParticle
#include "Render/Terrain/ZzzLodTerrain.h"  // RequestTerrainHeight
#include "Render/Textures/ZzzOpenglUtil.h" // BindTexture, Enable/DisableAlphaBlend, rand_fps_check
#include "Engine/Object/ZzzCharacter.h"    // Hero
#include "World/MapInfra/MapManager.h"     // gMapManager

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
    constexpr float BURNING_RED = 0.55f;
    constexpr float BURNING_GREEN = 0.14f;
    constexpr float BURNING_BLUE = 0.02f;
    constexpr float WARNING_RED = 0.45f;
    constexpr float WARNING_GREEN = 0.36f;
    constexpr float WARNING_BLUE = 0.04f;
    constexpr float WATER_RED = 0.04f;        // the hit of a burst of the Hydra
    constexpr float WATER_GREEN = 0.30f;
    constexpr float WATER_BLUE = 0.60f;
    constexpr int FLAG_BURNING = 1;
    constexpr int FLAG_WATER = 2;
    constexpr int FLAG_POISON = 4;        // the pools of Selupan

    constexpr float POISON_RED = 0.10f;
    constexpr float POISON_GREEN = 0.45f;
    constexpr float POISON_BLUE = 0.05f;
    constexpr float PULSE_BASE = 0.7f;
    constexpr float PULSE_AMOUNT = 0.3f;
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

    void Corner(int tileX, int tileY, float out[3])
    {
        out[0] = static_cast<float>(tileX) * TERRAIN_SCALE;
        out[1] = static_cast<float>(tileY) * TERRAIN_SCALE;
        out[2] = RequestTerrainHeight(out[0], out[1]) + GROUND_OFFSET;
    }

    void RenderPatch(const Patch& patch)
    {
        const double speed = patch.burning ? BURNING_PULSE_SPEED : WARNING_PULSE_SPEED;
        const float pulse = PULSE_BASE + PULSE_AMOUNT * static_cast<float>(std::sin(WorldTime * speed + patch.x));
        const float color[3] = {
            (patch.poison ? POISON_RED * (patch.burning ? 1.0f : 0.5f) : patch.burning ? (patch.water ? WATER_RED : BURNING_RED) : WARNING_RED) * pulse,
            (patch.poison ? POISON_GREEN * (patch.burning ? 1.0f : 0.5f) : patch.burning ? (patch.water ? WATER_GREEN : BURNING_GREEN) : WARNING_GREEN) * pulse,
            (patch.poison ? POISON_BLUE * (patch.burning ? 1.0f : 0.5f) : patch.burning ? (patch.water ? WATER_BLUE : BURNING_BLUE) : WARNING_BLUE) * pulse,
        };

        for (int x = patch.x - patch.radius; x <= patch.x + patch.radius; ++x)
        {
            for (int y = patch.y - patch.radius; y <= patch.y + patch.radius; ++y)
            {
                float corners[4][3];
                Corner(x, y, corners[0]);
                Corner(x + 1, y, corners[1]);
                Corner(x + 1, y + 1, corners[2]);
                Corner(x, y + 1, corners[3]);
                IR::Begin(GL_QUADS);
                for (int i = 0; i < 4; ++i)
                {
                    IR::TexCoord2f(TEXTURE_CENTRE, TEXTURE_CENTRE);
                    IR::Color3fv(color);
                    IR::Vertex3fv(corners[i]);
                }
                IR::End();
            }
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

    EnableAlphaBlend();
    DisableCullFace();
    DisableDepthMask();
    BindTexture(BITMAP_LIGHT);
    for (const Patch& patch : s_patches)
    {
        if (IsNear(patch))
            RenderPatch(patch);
    }
    EnableDepthMask();
    EnableCullFace();
    DisableAlphaBlend();
}

}
