#include "stdafx.h"
#include "World/Moba/MobaWalkSync.h"

#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace World::Moba::WalkSync
{
namespace
{
    constexpr double SPEED_LIFETIME_MS = 3000.0;   // the server repeats the speeds every second
    constexpr float DIAGONAL_EXTRA = 0.414f;       // a diagonal tile takes this much longer than a straight one
    constexpr float MIN_PACE = 0.85f;
    constexpr float MAX_PACE = 1.5f;
    constexpr float MAX_PACE_FAR = 2.0f;
    constexpr float FAR_LAG_TILES = 4.0f;
    constexpr float ARRIVAL_MARGIN = 0.97f;        // arrive a moment after the server, so the next stretch is joined without a stop
    constexpr float MIN_STRETCH_TILES = 1.0f;

    struct Speed
    {
        float value = 0.f;
        double atMs = 0.0;
    };

    std::unordered_map<int, Speed> s_speeds;
    Stats s_stats;

    // Walking distance in tiles over a grid with diagonal steps.
    float WalkingDistance(const TilePoint& from, const TilePoint& to)
    {
        const float dx = std::fabs(to.x - from.x);
        const float dy = std::fabs(to.y - from.y);
        return std::max(dx, dy) + (DIAGONAL_EXTRA * std::min(dx, dy));
    }

    bool PointsBackwards(const TilePoint& drawn, const TilePoint& source, const TilePoint& target)
    {
        if (WalkingDistance(drawn, target) < MIN_STRETCH_TILES || WalkingDistance(source, target) < MIN_STRETCH_TILES)
            return false;

        const float dot = ((target.x - source.x) * (target.x - drawn.x)) + ((target.y - source.y) * (target.y - drawn.y));
        return dot < 0.f;
    }
}

void SetSpeed(int key, float speed, double nowMs)
{
    s_speeds[key] = Speed{ speed, nowMs };
}

float SpeedOf(int key, double nowMs)
{
    const auto found = s_speeds.find(key);
    if (found == s_speeds.end() || nowMs - found->second.atMs > SPEED_LIFETIME_MS)
        return 0.f;

    return found->second.value;
}

float PaceFor(const TilePoint& drawn, const TilePoint& source, const TilePoint& target)
{
    const float serverDistance = std::max(MIN_STRETCH_TILES, WalkingDistance(source, target));
    const float clientDistance = WalkingDistance(drawn, target);
    const float maxPace = clientDistance - serverDistance > FAR_LAG_TILES ? MAX_PACE_FAR : MAX_PACE;
    const float pace = std::clamp((clientDistance / serverDistance) * ARRIVAL_MARGIN, MIN_PACE, maxPace);

    ++s_stats.walks;
    s_stats.back += PointsBackwards(drawn, source, target) ? 1 : 0;
    s_stats.paceSum += pace;
    s_stats.paceMax = std::max(s_stats.paceMax, pace);
    return pace;
}

Stats TakeStats()
{
    const Stats taken = s_stats;
    s_stats = Stats{};
    return taken;
}
}
