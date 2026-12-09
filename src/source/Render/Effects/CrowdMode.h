#pragma once

class CHARACTER;

// Automatic crowd mode (MOBA arena and normal MU maps): when many players are on screen, the ones far from the view get a cheaper picture so the frame
// rate holds. Only the picture changes, never the game. The hero, the hovered character and the target are always drawn complete.
//
//   Full     everything.
//   Reduced  equipment drawn as +13 at most, no excellent glow, no set aura (wings, weapons and normal glow stay); the shadow of the
//            body, wings and weapons is replaced by one soft dark spot on the ground (RenderBlobShadow).
//   Minimal  Reduced, and also no pet.
//
// How many players are on screen sets the level (with hysteresis, so it does not flicker at a threshold); the distance to the focus
// of the camera (not to the hero) says who stays complete: the nearest ones first.
namespace Render::Effects::CrowdMode
{
    enum class Tier : int
    {
        Full = 0,
        Reduced = 1,
        Minimal = 2,
    };

    void SetEnabled(bool enabled);
    bool Enabled();

    // Once per frame, before the characters are drawn: counts the players on screen and gives each one its tier.
    void BeginFrame();

    // Tier of a character this frame (Full for the hero and for whatever is not in the table).
    Tier TierOf(const CHARACTER* character);

    // Tier of the character being drawn right now (Full outside ReducedEquipment::ScopedLevelCap).
    Tier Current();
    void SetCurrent(Tier tier);

    // One soft dark spot under a character (subtractive blend of the flare texture on the terrain), drawn in place of its planar shadows.
    // Call it right after the character is drawn.
    void RenderBlobShadow(const CHARACTER* character);

    // For the load test: 0 = everybody complete, 1 = some reduced, 2 = some minimal; and how many players were counted.
    int Level();
    int PlayerCount();
}
