#pragma once

// MOBA walk sync: how the other champions (bots and people) are drawn walking.
// The server sends their real walking speed every second (C2 D5 37): the client cannot tell it from their looks, so it drew them
// slower than they move and then hurried at double or triple speed, which looked jerky. Each walk packet also gets a pace: the
// stretch the client still has to cover against the one the server covers, so a small lag is recovered smoothly along the stretch.
namespace World::Moba::WalkSync
{
    // From this speed on a champion shows the running animation.
    constexpr float RUN_SPEED = 15.f;

    // A position in tiles (the centre of tile 3 is 3.0).
    struct TilePoint
    {
        float x = 0.f;
        float y = 0.f;
    };

    // What the walk packets of the other champions asked for since the last TakeStats().
    struct Stats
    {
        int walks = 0;
        int back = 0;          // the client was ahead of the server and had to turn back
        float paceSum = 0.f;
        float paceMax = 0.f;
    };

    void SetSpeed(int key, float speed, double nowMs);

    // The speed of the champion with this key, or 0 if the server has not sent a recent one.
    float SpeedOf(int key, double nowMs);

    // The factor on the speed for a new stretch: the server walks from source to target while the client walks from where it draws.
    float PaceFor(const TilePoint& drawn, const TilePoint& source, const TilePoint& target);

    Stats TakeStats();
}
