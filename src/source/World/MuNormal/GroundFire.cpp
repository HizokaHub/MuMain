#include "stdafx.h"
#include "World/MuNormal/GroundFire.h"

#include "Render/Core/ImmediateRenderer.h" // IR::Begin / Vertex3fv
#include "Render/Effects/ZzzEffect.h"      // CreateParticle
#include "Render/Terrain/ZzzLodTerrain.h"  // RequestTerrainHeight
#include "Render/Textures/ZzzOpenglUtil.h" // BindTexture, Enable/DisableAlphaBlend, rand_fps_check
#include "Engine/Object/ZzzCharacter.h"    // Hero
#include "World/MapInfra/MapManager.h"     // gMapManager
#include "World/GameMaps/GMHellas.h"        // IsWaterTerrain

#include <algorithm>
#include <cmath>
#include <utility>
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

    // The ring of the Ice Queen is drawn as frost: rounded edges instead of one square per tile, and crystals of ice
    // where it hits. The server sends the same squares as for the other bosses, so she is recognised by her presence.
    constexpr Rgb FROST_WARNING_FILL = { 0.05f, 0.48f, 1.00f };
    constexpr Rgb FROST_HIT_FILL = { 0.02f, 0.34f, 0.95f };
    constexpr Rgb FROST_GLINT = { 0.82f, 0.97f, 1.00f };
    constexpr Rgb FROST_WARNING_RIM = { 0.00f, 0.16f, 0.82f };  // dark: a light edge is lost on snow
    constexpr float FROST_WARNING_ALPHA = 0.58f;
    constexpr float FROST_HIT_ALPHA = 0.66f;
    constexpr int FROST_STEPS = 4;                  // pieces per tile and side
    constexpr float FROST_GRAIN = 38.f;             // world units of one spot of frost
    // The fire of the Balrog is drawn the same way, as embers which crawl over the floor.
    constexpr Rgb EMBER_WARNING_FILL = { 1.00f, 0.55f, 0.00f };
    constexpr Rgb EMBER_WARNING_RIM = { 0.85f, 0.22f, 0.00f };
    constexpr Rgb EMBER_WARNING_GLINT = { 1.00f, 0.90f, 0.25f };
    constexpr Rgb EMBER_HIT_FILL = { 0.55f, 0.03f, 0.00f };
    constexpr Rgb EMBER_HIT_RIM = { 1.00f, 0.45f, 0.00f };
    constexpr Rgb EMBER_HIT_GLINT = { 1.00f, 0.70f, 0.05f };
    constexpr float EMBER_WARNING_ALPHA = 0.46f;
    constexpr float EMBER_HIT_ALPHA = 0.66f;
    constexpr double EMBER_CRAWL = 0.035;           // world units per millisecond
    constexpr float CRYSTAL_SPACING = 2.0f;         // tiles between two crystals of a hit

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

    bool IsMonsterHere(int monster)
    {
        for (int i = 0; i < MAX_CHARACTERS_CLIENT; ++i)
        {
            const CHARACTER& character = CharactersClient[i];
            if (character.Object.Live && character.MonsterIndex == monster)
                return true;
        }

        return false;
    }

    // The colors of one smooth area.
    struct Look
    {
        Rgb fill;
        Rgb rim;
        Rgb glint;
        float alpha;
        float drift;    // how far the grain has crawled
    };

    float SmoothStep(float from, float to, float value)
    {
        const float t = std::fmax(0.f, std::fmin(1.f, (value - from) / (to - from)));
        return t * t * (3.f - 2.f * t);
    }

    float Hash(int x, int y)
    {
        unsigned int h = static_cast<unsigned int>(x) * 374761393u + static_cast<unsigned int>(y) * 668265263u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return static_cast<float>((h ^ (h >> 16)) & 1023u) / 1023.f;
    }

    // Soft spots which stay at their place on the floor, between 0 and 1.
    float Grain(float x, float y)
    {
        const float gx = x / FROST_GRAIN;
        const float gy = y / FROST_GRAIN;
        const int ix = static_cast<int>(std::floor(gx));
        const int iy = static_cast<int>(std::floor(gy));
        const float fx = SmoothStep(0.f, 1.f, gx - static_cast<float>(ix));
        const float fy = SmoothStep(0.f, 1.f, gy - static_cast<float>(iy));
        const float low = Hash(ix, iy) + (Hash(ix + 1, iy) - Hash(ix, iy)) * fx;
        const float high = Hash(ix, iy + 1) + (Hash(ix + 1, iy + 1) - Hash(ix, iy + 1)) * fx;
        return low + (high - low) * fy;
    }

    // How much of the neighborhood of a tile is marked: 0.5 is where the edge runs, so straight edges stay where the
    // tiles end and the steps of a circle become round.
    float Coverage(const std::vector<bool>& tiles, int x, int y)
    {
        float sum = 0.f;
        for (int dx = -1; dx <= 1; ++dx)
        {
            for (int dy = -1; dy <= 1; ++dy)
            {
                const int column = x + dx;
                const int row = y + dy;
                if (column >= 0 && row >= 0 && column < MAP_SIZE && row < MAP_SIZE && tiles[row * MAP_SIZE + column])
                    sum += static_cast<float>((2 - std::abs(dx)) * (2 - std::abs(dy)));
            }
        }

        return sum / 16.f;
    }

    void RenderSmooth(const Look& look, bool isWarning, const std::vector<bool>& tiles, const std::vector<int>& used)
    {
        if (used.empty())
            return;

        int minX = MAP_SIZE, minY = MAP_SIZE, maxX = 0, maxY = 0;
        for (const int index : used)
        {
            minX = std::min(minX, index % MAP_SIZE);
            maxX = std::max(maxX, index % MAP_SIZE);
            minY = std::min(minY, index / MAP_SIZE);
            maxY = std::max(maxY, index / MAP_SIZE);
        }

        // Coverage at the tile centres, with one free tile around.
        const int width = maxX - minX + 5;
        const int height = maxY - minY + 5;
        std::vector<float> field(width * height);
        for (int x = 0; x < width; ++x)
        {
            for (int y = 0; y < height; ++y)
                field[y * width + x] = Coverage(tiles, minX - 2 + x, minY - 2 + y);
        }

        const double speed = isWarning ? WARNING_PULSE_SPEED * 0.5 : BURNING_PULSE_SPEED;
        const float pulse = PULSE_BASE + PULSE_AMOUNT * static_cast<float>(std::sin(WorldTime * speed));
        const Rgb& fill = look.fill;
        const float fillAlpha = look.alpha * pulse;

        const int columns = (maxX - minX + 3) * FROST_STEPS;
        const int rows = (maxY - minY + 3) * FROST_STEPS;
        struct Point
        {
            Rgb color;
            float alpha;
        };
        std::vector<Point> points((columns + 1) * (rows + 1));
        const float step = TERRAIN_SCALE / FROST_STEPS;
        const float originX = static_cast<float>(minX - 1) * TERRAIN_SCALE;
        const float originY = static_cast<float>(minY - 1) * TERRAIN_SCALE;
        for (int i = 0; i <= columns; ++i)
        {
            for (int j = 0; j <= rows; ++j)
            {
                // In tile centres of the field, which starts two tiles before the marked ones.
                const float u = static_cast<float>(i) / FROST_STEPS + 0.5f;
                const float v = static_cast<float>(j) / FROST_STEPS + 0.5f;
                const int iu = std::min(static_cast<int>(u), width - 2);
                const int iv = std::min(static_cast<int>(v), height - 2);
                const float fu = u - static_cast<float>(iu);
                const float fv = v - static_cast<float>(iv);
                const float low = field[iv * width + iu] * (1.f - fu) + field[iv * width + iu + 1] * fu;
                const float high = field[(iv + 1) * width + iu] * (1.f - fu) + field[(iv + 1) * width + iu + 1] * fu;
                const float cover = low * (1.f - fv) + high * fv;

                const float x = originX + static_cast<float>(i) * step;
                const float y = originY + static_cast<float>(j) * step;
                const float grain = Grain(x + look.drift, y + look.drift * 0.6f);
                const float inside = SmoothStep(0.44f, 0.56f, cover);
                const float rim = std::fmax(0.f, 1.f - std::fabs(cover - 0.5f) / 0.2f);
                const float glint = inside * SmoothStep(0.72f, 0.95f, grain) * 0.7f;
                const Rgb& edge = look.rim;
                const float edgeShare = SmoothStep(0.15f, 0.75f, rim);
                const auto mix = [=](float base, float light, float border)
                {
                    const float spotted = base + (light - base) * glint;
                    return spotted + (border - spotted) * edgeShare;
                };
                Point& point = points[j * (columns + 1) + i];
                point.color = { mix(fill.red, look.glint.red, edge.red),
                    mix(fill.green, look.glint.green, edge.green),
                    mix(fill.blue, look.glint.blue, edge.blue) };
                point.alpha = std::fmax(inside * fillAlpha * (0.55f + 0.9f * grain), rim * EDGE_ALPHA * pulse);
            }
        }

        IR::Begin(GL_QUADS);
        for (int i = 0; i < columns; ++i)
        {
            for (int j = 0; j < rows; ++j)
            {
                const int corners[4][2] = { { i, j }, { i + 1, j }, { i + 1, j + 1 }, { i, j + 1 } };
                bool isVisible = false;
                for (const auto& corner : corners)
                    isVisible |= points[corner[1] * (columns + 1) + corner[0]].alpha > 0.01f;
                if (!isVisible)
                    continue;
                for (const auto& corner : corners)
                {
                    const Point& point = points[corner[1] * (columns + 1) + corner[0]];
                    Vertex(originX + static_cast<float>(corner[0]) * step, originY + static_cast<float>(corner[1]) * step, point.color, point.alpha);
                }
            }
        }

        IR::End();
    }

    // Crystals of ice grow out of the marked floor when the ring hits.
    void SpawnCrystals()
    {
        std::vector<std::pair<float, float>> places;
        for (const Patch& patch : s_patches)
        {
            if (!patch.burning || !patch.water || !IsNear(patch))
                continue;
            for (int x = patch.x - patch.radius; x <= patch.x + patch.radius; ++x)
            {
                for (int y = patch.y - patch.radius; y <= patch.y + patch.radius; ++y)
                {
                    const float tileX = static_cast<float>(x) + 0.5f;
                    const float tileY = static_cast<float>(y) + 0.5f;
                    const bool isFree = std::none_of(places.begin(), places.end(), [=](const auto& place)
                        {
                            return std::hypot(place.first - tileX, place.second - tileY) < CRYSTAL_SPACING;
                        });
                    if (isFree)
                        places.emplace_back(tileX, tileY);
                }
            }
        }

        for (const auto& place : places)
        {
            vec3_t position;
            position[0] = (place.first + Hash(static_cast<int>(place.second), static_cast<int>(place.first)) * 0.6f - 0.3f) * TERRAIN_SCALE;
            position[1] = (place.second + Hash(static_cast<int>(place.first), static_cast<int>(place.second)) * 0.6f - 0.3f) * TERRAIN_SCALE;
            position[2] = RequestTerrainHeight(position[0], position[1]);
            vec3_t angle = { 0.f, 0.f, static_cast<float>(rand() % 360) };
            vec3_t light = { 1.f, 1.f, 1.f };
            CreateEffect(MODEL_ICE, position, angle, light);
            CreateEffect(MODEL_ICE_SMALL, position, angle, light);
        }
    }

    bool HasIceHit()
    {
        return std::any_of(s_patches.begin(), s_patches.end(), [](const Patch& patch) { return patch.burning && patch.water; });
    }

    void RenderPatches()
    {
        const bool isFrost = IsMonsterHere(MONSTER_ICE_QUEEN);
        const bool isEmber = !isFrost && IsMonsterHere(MONSTER_BALROG);
        const float crawl = static_cast<float>(std::fmod(WorldTime * EMBER_CRAWL, 100000.0));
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

            const auto type = static_cast<Kind>(kind);
            if (isFrost && type == Kind::Warning)
                RenderSmooth({ FROST_WARNING_FILL, FROST_WARNING_RIM, FROST_GLINT, FROST_WARNING_ALPHA, 0.f }, true, s_tiles, s_used);
            else if (isFrost && type == Kind::Water)
                RenderSmooth({ FROST_HIT_FILL, FROST_GLINT, FROST_GLINT, FROST_HIT_ALPHA, 0.f }, false, s_tiles, s_used);
            else if (isEmber && type == Kind::Warning)
                RenderSmooth({ EMBER_WARNING_FILL, EMBER_WARNING_RIM, EMBER_WARNING_GLINT, EMBER_WARNING_ALPHA, crawl }, true, s_tiles, s_used);
            else if (isEmber && type == Kind::Burning)
                RenderSmooth({ EMBER_HIT_FILL, EMBER_HIT_RIM, EMBER_HIT_GLINT, EMBER_HIT_ALPHA, crawl }, false, s_tiles, s_used);
            else
                RenderKind(type, s_tiles, s_used);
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

    const bool hadIceHit = HasIceHit();
    s_patches.clear();
    for (int i = 0; i < count; ++i)
    {
        const unsigned char* data = ReceiveBuffer + HEADER_LENGTH + i * PATCH_LENGTH;
        s_patches.push_back({ data[0], data[1], data[2], (data[3] & FLAG_BURNING) != 0, (data[3] & FLAG_WATER) != 0, (data[3] & FLAG_POISON) != 0 });
    }

    s_lastReceivedMs = WorldTime;
    s_world = gMapManager.WorldActive;
    if (!hadIceHit && HasIceHit() && IsMonsterHere(MONSTER_ICE_QUEEN))
        SpawnCrystals();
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
