#pragma once

#include <string>

// MOBA: client-only load test. Local copies of equipped champions (the server never knows about them) around the hero, a plan of steps read from a text file,
// and the counters of what the client throws away because one of its fixed-size lists is full.
//
// Console commands:
//   $copias <n> [t0|t1|t2|t3] [flags]   creates n copies (0 removes them)
//   $bench <file>                       runs every step of the file (next to Main.exe), one "[MOBA-BENCH]" line in MuError.log per step
//   $bench stop                         stops the run and removes the copies
// Flags: sinset sinarmas sinalas sinmascota sinbrillo skills sinsombras sinparticulas sinsprites sinjoints sinefectos sinmodelos
//        sincasco sinpecho sinpantalon singuantes sinbotas sinexc nivel<0..15> mascota<1..3>
namespace World::Moba::Bench
{
    enum class Pool
    {
        Character,
        Mount,
        Particle,
        Sprite,
        Joint,
        Effect,
        Blur,
        Point,
        Count
    };

    // A new object did not fit in its list and will not be seen.
    void CountDrop(Pool pool);

    // True while a step measures without character shadows.
    bool ShadowsDisabled();

    // Handles "$copias" and "$bench"; false when the command is another one.
    bool Command(const std::wstring& command);

    // Once per frame, in every scene.
    void Update();
}
