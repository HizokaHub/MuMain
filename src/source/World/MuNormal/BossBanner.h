#pragma once

// MU normal: the banner on the right which offers the boss rooms (countdown with "Anotarme", "Anotado", "Entrar").
// The server sends it every second (C1 len D5 43 state seconds title); a click answers with C1 04 D5 43.
//
// The server decides everything; this only draws and reports the click. The banner drops by itself if the server
// stops sending it.
namespace World::MuNormal::BossBanner
{
    // Handles the packet C1 len D5 43.
    void Receive(const unsigned char* ReceiveBuffer);

    // Once per frame, before the world handles the mouse: keeps clicks on the banner away from the world.
    void Update();

    // Draws the banner over the HUD.
    void Render();
}
