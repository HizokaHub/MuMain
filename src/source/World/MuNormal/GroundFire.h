#pragma once

// MU normal: the fire which the Balrog leaves on the ground of his boss room. The server sends all patches every
// second (C1 len D5 39 count {x y radius flags}); an announced patch glows yellow, a burning one is red with flames.
// The lines of the bursts of the Hydra come the same way, marked as water (flag 2): their hit is blue.
//
// The server does the damage; this only draws. Patches drop by themselves if the server stops sending them.
namespace World::MuNormal::GroundFire
{
    // Handles the packet C1 len D5 39.
    void Receive(const unsigned char* ReceiveBuffer);

    // Once per frame: drops old patches and throws up flames on the burning ones.
    void Update();

    // Draws the glowing tiles in the 3D pass, after the effects.
    void Render();
}
