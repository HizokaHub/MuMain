#include "stdafx.h"
#include "World/Moba/MobaBaseAura.h"

#include "Render/Core/ImmediateRenderer.h" // IR::Begin / Vertex3fv
#include "Render/Sprites/GlobalBitmap.h"   // Bitmaps
#include "Render/Terrain/ZzzLodTerrain.h"  // RequestTerrainHeight, RequestTerrainLight
#include "Render/Textures/ZzzOpenglUtil.h" // BindTexture, blend, depth and cull state
#include "World/MapInfra/MapManager.h"     // gMapManager, WD_200_MOBA_ARENA

#include <algorithm>
#include <cmath>
#include "World/Moba/MobaMapVariant.h"

extern double WorldTime;

namespace World::Moba::BaseAura
{

namespace
{
    struct Centre { int x; int y; };

    // The blue and the red vendor of each arena.
    const Centre CLASSIC_CENTRES[] = { { 118, 13 }, { 118, 244 } };
    const Centre ECLIPSE_CENTRES[] = { { 128, 13 }, { 128, 242 } };
    constexpr float FLOOR_RADIUS_TILES = 4.75f;                  // same as CASILLAS_DE_RADIO in tools/generar_piso_base_moba.py
    constexpr float TILE_CENTRE = 0.5f;
    constexpr float TWO_PI = 6.2831853f;
    constexpr int ANGLE_STEPS = 96;

    constexpr const wchar_t* FloorTexturePath = L"Data\\Custom\\Moba\\BaseFloor.jpg";
    constexpr const wchar_t* GlowTexturePath = L"Data\\Custom\\Moba\\BaseFloorGlow.jpg";

    // Heights over the terrain (world units). The flat part stays under the shadows of the characters, which are drawn 5 units over the ground.
    constexpr float FLOOR_LIFT = 3.f;
    constexpr float RIM_LIFT = 17.f;
    constexpr float GLOW_LIFT = 1.f;                             // over the floor, so the glow does not flicker with it

    // How the relief takes the light: a fixed sun from one side brightens the slopes which face it.
    constexpr float SUN_ANGLE = 2.2f;
    constexpr float FLAT_SHADE = 1.f;
    constexpr float RIM_TOP_SHADE = 1.2f;
    constexpr float RIM_INNER_SHADE = 0.6f;
    constexpr float RIM_OUTER_SHADE = 0.75f;
    constexpr float SLOPE_SUN = 0.3f;

    constexpr float GLOW_RED = 0.10f;
    constexpr float GLOW_GREEN = 0.55f;
    constexpr float GLOW_BLUE = 0.22f;
    constexpr float GLOW_BASE = 0.75f;
    constexpr float GLOW_PULSE = 0.25f;
    constexpr double GLOW_SPEED = 0.003;                         // radians per millisecond

    // A ring of the surface, between two radii (fractions of the floor radius). `facing` is 1 for a slope which faces out, -1 for one which faces the
    // centre and 0 for a flat ring.
    struct Band
    {
        float inner, outer;
        float innerLift, outerLift;
        float shade;
        float facing;
    };

    // The flat part is split in rings so it follows the ground; the rim rises from 0.885, is flat on top and drops to the ground at the edge.
    constexpr Band FLAT_BANDS[] =
    {
        { 0.000f, 0.200f, FLOOR_LIFT, FLOOR_LIFT, FLAT_SHADE, 0.f },
        { 0.200f, 0.400f, FLOOR_LIFT, FLOOR_LIFT, FLAT_SHADE, 0.f },
        { 0.400f, 0.560f, FLOOR_LIFT, FLOOR_LIFT, FLAT_SHADE, 0.f },
        { 0.560f, 0.720f, FLOOR_LIFT, FLOOR_LIFT, FLAT_SHADE, 0.f },
        { 0.720f, 0.885f, FLOOR_LIFT, FLOOR_LIFT, FLAT_SHADE, 0.f },
    };

    constexpr Band RIM_BANDS[] =
    {
        { 0.885f, 0.902f, FLOOR_LIFT, RIM_LIFT, RIM_INNER_SHADE, -1.f },
        { 0.902f, 0.975f, RIM_LIFT, RIM_LIFT, RIM_TOP_SHADE, 0.f },
        { 0.975f, 1.000f, RIM_LIFT, 0.f, RIM_OUTER_SHADE, 1.f },
    };

    int s_floorTexture = -1;
    int s_glowTexture = -1;

    // Loads the two textures the first time; returns whether the floor can be drawn.
    bool EnsureTextures()
    {
        if (s_floorTexture < 0)
        {
            s_floorTexture = static_cast<int>(Bitmaps.LoadImage(FloorTexturePath, GL_LINEAR, GL_CLAMP_TO_EDGE));
            s_glowTexture = static_cast<int>(Bitmaps.LoadImage(GlowTexturePath, GL_LINEAR, GL_CLAMP_TO_EDGE));
        }

        return s_floorTexture != BITMAP_UNKNOWN;
    }

    // One corner of the surface, with the colour `tint` laid over the light of the ground there.
    void Corner(float cx, float cy, float angle, float fraction, float lift, const float tint[3], bool takesGroundLight)
    {
        const float radius = fraction * FLOOR_RADIUS_TILES * TERRAIN_SCALE;
        float position[3] = { cx + cosf(angle) * radius, cy + sinf(angle) * radius, 0.f };
        position[2] = RequestTerrainHeight(position[0], position[1]) + lift;

        float color[3] = { tint[0], tint[1], tint[2] };
        if (takesGroundLight)
        {
            vec3_t ground;
            RequestTerrainLight(position[0], position[1], ground);
            for (int i = 0; i < 3; ++i)
                color[i] = std::min(1.f, tint[i] * ground[i]);
        }

        IR::TexCoord2f(0.5f + 0.5f * fraction * cosf(angle), 0.5f + 0.5f * fraction * sinf(angle));
        IR::Color3fv(color);
        IR::Vertex3fv(position);
    }

    template <size_t Count>
    void RenderBands(float cx, float cy, const Band (&bands)[Count], const float color[3], float extraLift, bool takesGroundLight)
    {
        IR::Begin(GL_QUADS);
        for (const Band& band : bands)
        {
            for (int step = 0; step < ANGLE_STEPS; ++step)
            {
                const float from = TWO_PI * static_cast<float>(step) / ANGLE_STEPS;
                const float to = TWO_PI * static_cast<float>(step + 1) / ANGLE_STEPS;
                const float shade = band.shade + SLOPE_SUN * band.facing * cosf((from + to) * 0.5f - SUN_ANGLE);
                const float tint[3] = { color[0] * shade, color[1] * shade, color[2] * shade };
                Corner(cx, cy, from, band.inner, band.innerLift + extraLift, tint, takesGroundLight);
                Corner(cx, cy, to, band.inner, band.innerLift + extraLift, tint, takesGroundLight);
                Corner(cx, cy, to, band.outer, band.outerLift + extraLift, tint, takesGroundLight);
                Corner(cx, cy, from, band.outer, band.outerLift + extraLift, tint, takesGroundLight);
            }
        }
        IR::End();
    }

    void RenderStone(float cx, float cy)
    {
        const float white[3] = { 1.f, 1.f, 1.f };
        DisableAlphaBlend();
        EnableDepthTest();
        EnableDepthMask();
        DisableCullFace();
        BindTexture(s_floorTexture);
        RenderBands(cx, cy, FLAT_BANDS, white, 0.f, true);
        RenderBands(cx, cy, RIM_BANDS, white, 0.f, true);
        EnableCullFace();
    }

    // The carvings glow green, with a slow pulse: it tells that the floor heals.
    void RenderGlow(float cx, float cy)
    {
        if (s_glowTexture == BITMAP_UNKNOWN)
            return;

        const float pulse = GLOW_BASE + GLOW_PULSE * static_cast<float>(std::sin(WorldTime * GLOW_SPEED));
        const float green[3] = { GLOW_RED * pulse, GLOW_GREEN * pulse, GLOW_BLUE * pulse };
        EnableAlphaBlend();
        BindTexture(s_glowTexture);
        RenderBands(cx, cy, FLAT_BANDS, green, GLOW_LIFT, false);
        EnableCullFace();
        EnableDepthMask();
        DisableAlphaBlend();
    }
}

void RenderFloor()
{
    if (gMapManager.WorldActive != WD_200_MOBA_ARENA || !EnsureTextures())
        return;

    for (const Centre& centre : World::Moba::IsEclipseMap() ? ECLIPSE_CENTRES : CLASSIC_CENTRES)
    {
        const float cx = (static_cast<float>(centre.x) + TILE_CENTRE) * TERRAIN_SCALE;
        const float cy = (static_cast<float>(centre.y) + TILE_CENTRE) * TERRAIN_SCALE;
        RenderStone(cx, cy);
        RenderGlow(cx, cy);
    }
}

}
