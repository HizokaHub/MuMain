#pragma once

// MU normal: the window of the vault of the boss prizes. "/baul" makes the server send the list
// (C1 len D5 45 total count {group number level hours}); the buttons answer with C1 05 D5 45 index (0xFF = all).
//
// The server decides everything; this only draws and reports the clicks.
namespace World::MuNormal::BossVault
{
    // Handles the packet C1 len D5 45. It opens the window, or refreshes it if it is open.
    void Receive(const unsigned char* ReceiveBuffer);

    // Once per frame, before the world handles the mouse: keeps clicks on the window away from the world.
    void Update();

    // Closes the window if it is open (the Escape key). True if it was open.
    bool Close();

    // Draws the window over the HUD.
    void Render();
}
