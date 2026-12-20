#pragma once

struct CHARACTER;

// MU normal: the title "Cazadragones" of whoever hit the Red Dragon the most. Who has it wears a red fire aura and the
// title over the name for 72 hours (the server counts them). The server sends the keys of the players that have it:
// C1 len D5 3B count {key high, key low} ... every few seconds; without news for a while the list is dropped.
//
// The server decides who has the title; this only draws it.
namespace World::MuNormal::DragonSlayer
{
    // Handles the packet C1 len D5 3B.
    void Receive(const unsigned char* ReceiveBuffer);

    // Once per frame for every character: throws up the red fire around the ones with the title.
    void Apply(CHARACTER* c);

    // Draws the title in the line over the name box at (x, y); width is the width of the name box.
    void RenderTitle(const CHARACTER* owner, int x, int y, int width);
}
