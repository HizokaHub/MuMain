#include "stdafx.h"
#include "World/MuNormal/BossFlight.h"

#include "Audio/DSPlaySound.h"             // PlayBuffer
#include "Engine/AI/ZzzAI.h"               // SetAction
#include "Engine/Object/ZzzCharacter.h"    // CHARACTER, SetPlayerStop
#include "Render/Effects/ZzzEffect.h"      // CreateParticleFpsChecked, CreateSprite
#include "Render/Terrain/ZzzLodTerrain.h"  // RequestTerrainHeight
#include "Render/Textures/ZzzOpenglUtil.h" // FPS_ANIMATION_FACTOR, rand_fps_check

#include <algorithm>
#include <cmath>

extern double WorldTime;

namespace World::MuNormal::BossFlight
{

namespace
{
    constexpr int PACKET_LENGTH = 7;
    constexpr int KEY_MASK = 0x7FFF;
    constexpr int NO_KEY = -1;

    // The server repeats the state every second; without news for this long the dragon lands.
    constexpr double EXPIRE_MS = 3000.0;

    // World units, a tile has 100. The dragon rises and falls at this speed per animation frame (25 per second).
    constexpr float FLIGHT_HEIGHT = 380.f;
    constexpr float CLIMB_PER_FRAME = 6.f;
    constexpr float BOB_HEIGHT = 30.f;
    constexpr double BOB_SPEED = 0.0025;  // radians per millisecond

    // The animation of the wings is the "appear" action of the model, the same one of the dragons that cross the sky in Aida.
    constexpr int FLYING_ACTION = MONSTER01_DIE + 1;
    constexpr float FLYING_PLAY_SPEED = 0.5f;

    // The mouth of the dragon is the bone 11, the fire comes a little in front of it.
    constexpr int MOUTH_BONE = 11;
    constexpr float MOUTH_FRONT = -50.f;
    constexpr float MOUTH_FLASH_SCALE = 1.f;
    constexpr int ROAR_EVERY_FRAMES = 128;

    int s_key = NO_KEY;
    bool s_wantsToFly = false;
    double s_receivedMs = 0.0;
    float s_lift = 0.f;
    bool s_airborne = false;

    bool IsFlightOrdered()
    {
        return s_wantsToFly && WorldTime - s_receivedMs <= EXPIRE_MS;
    }

    void MoveLift()
    {
        const float target = IsFlightOrdered() ? FLIGHT_HEIGHT : 0.f;
        const float step = CLIMB_PER_FRAME * FPS_ANIMATION_FACTOR;
        if (s_lift < target)
            s_lift = std::min(target, s_lift + step);
        else
            s_lift = std::max(target, s_lift - step);
    }

    void Breathe(OBJECT* o)
    {
        if (o->BoneTransform == nullptr)
            return;

        vec3_t front = { 0.f, MOUTH_FRONT, 0.f };
        vec3_t mouth;
        Models[o->Type].TransformPosition(o->BoneTransform[MOUTH_BONE], front, mouth, true);

        vec3_t red = { 1.f, 0.f, 0.f };
        vec3_t white = { 1.f, 1.f, 1.f };
        CreateSprite(BITMAP_LIGHTNING + 1, mouth, MOUTH_FLASH_SCALE, red, o);
        CreateParticleFpsChecked(BITMAP_FIRE, mouth, o->Angle, white);
    }

    void Fly(CHARACTER* c)
    {
        OBJECT* o = &c->Object;
        s_airborne = true;

        Models[o->Type].Actions[FLYING_ACTION].PlaySpeed = FLYING_PLAY_SPEED;
        SetAction(o, FLYING_ACTION);

        const float bob = static_cast<float>(std::sin(WorldTime * BOB_SPEED)) * BOB_HEIGHT * (s_lift / FLIGHT_HEIGHT);
        o->Position[2] = RequestTerrainHeight(o->Position[0], o->Position[1]) + s_lift + bob;

        Breathe(o);
        if (rand_fps_check(ROAR_EVERY_FRAMES))
            PlayBuffer(SOUND_MONSTER_BULLATTACK1);
    }

    // On the ground again: he stands as any monster does.
    void Land(CHARACTER* c)
    {
        s_airborne = false;
        s_lift = 0.f;
        c->Object.Position[2] = RequestTerrainHeight(c->Object.Position[0], c->Object.Position[1]);
        SetPlayerStop(c);
    }
}

void Receive(const unsigned char* ReceiveBuffer)
{
    if (ReceiveBuffer[1] < PACKET_LENGTH)
        return;

    const bool flying = ReceiveBuffer[4] != 0;
    const int key = ((ReceiveBuffer[5] << 8) | ReceiveBuffer[6]) & KEY_MASK;
    if (key != s_key)
    {
        s_key = key;
        s_lift = 0.f;
        s_airborne = false;
    }

    s_wantsToFly = flying;
    s_receivedMs = WorldTime;
}

void Apply(CHARACTER* c)
{
    if (s_key == NO_KEY || c->Key != s_key || c->Dead != 0)
        return;

    MoveLift();
    if (s_lift > 0.f)
    {
        Fly(c);
        return;
    }

    if (s_airborne)
        Land(c);
}

}
