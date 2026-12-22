#pragma once

// MU normal: the boss Kundun has the model and the number of the Illusion of Kundun, which stays in Kalima with its
// own name. The server sends C1 06 D5 46 idHigh idLow every second to tell which one is the boss.
namespace World::MuNormal::KundunName
{
    // Handles the packet C1 06 D5 46.
    void Receive(const unsigned char* ReceiveBuffer);
}
