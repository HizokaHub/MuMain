#pragma once

struct CHARACTER;

// MU normal: the Red Dragon takes off, flies and lands. The server sends C1 07 D5 3A flying(0/1) idHigh idLow every
// second while he is in the air and once when he lands. The server does everything else (no damage in the air, the
// lines of fire, the small dragons); this only shows it: he flaps his wings, rises, breathes fire and comes down.
//
// Without news for a few seconds the dragon comes down by itself, so a lost packet never leaves him in the sky.
namespace World::MuNormal::BossFlight
{
    // Handles the packet C1 07 D5 3A.
    void Receive(const unsigned char* ReceiveBuffer);

    // Once per frame for every character: moves the one that flies. Does nothing for the others.
    void Apply(CHARACTER* c);
}
