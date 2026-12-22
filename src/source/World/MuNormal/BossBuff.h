#pragma once

// MU normal: the buffs of the bosses (defense of the Hydra, guild blessing of Erohim). The server sends the
// remaining seconds every ten seconds (C1 08 D5 44 defense blessing, high byte first); their icons stand in the
// row of the buffs, after the other icons.
namespace World::MuNormal::BossBuff
{
    // Handles the packet C1 len D5 44.
    void Receive(const unsigned char* ReceiveBuffer);

    // Draws the icons from the next free place of the buff row. Does nothing without buffs.
    void RenderIcon(float x, float y);

    // Draws the description while the mouse is on the icon at this place.
    void RenderTooltip(float x, float y);

    // Whether the mouse is on the icon at this place, so the click doesn't walk the character.
    bool IsMouseOn(float x, float y);
}
