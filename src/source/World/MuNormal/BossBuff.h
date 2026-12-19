#pragma once

// MU normal: the defense buff of the Hydra. The server sends the remaining seconds every ten seconds
// (C1 06 D5 44 seconds, high byte first); its icon stands in the row of the buffs, after the other icons.
namespace World::MuNormal::BossBuff
{
    // Handles the packet C1 06 D5 44.
    void Receive(const unsigned char* ReceiveBuffer);

    // Draws the icon at the next free place of the buff row. Does nothing without the buff.
    void RenderIcon(float x, float y);

    // Draws the description while the mouse is on the icon at this place.
    void RenderTooltip(float x, float y);

    // Whether the mouse is on the icon at this place, so the click doesn't walk the character.
    bool IsMouseOn(float x, float y);
}
