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
//        sin15modelos sin15luces sinaura sinpasadas sinfxmascota sinchrome4 (parts of the equipment)
//        sombrasimple (one ground decal per other character instead of the planar shadows)
//        reducidos (option "reduced effects") sinreserva (no room kept for skills) perfil (detailed lines per step)
//        efectoslejanos (the Minimal tier keeps its decoration effects, to compare)
//        entrada (no warm-up: the frames right after the copies appear count, to see model and texture load hitches)
// Each step also writes "median / p99 / over33 / hitches / longestRun" (frames above 33 ms, frames above twice the median, longest run above 33 ms).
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

    // Parts of the equipment a step can leave undrawn, to measure what each one costs.
    enum class Feature
    {
        Grade15Models,      // the pieces a +15 armor attaches to the body
        Grade15Lights,      // the lights and sparks of the +15 pieces and weapons
        SetAura,            // the extras of a complete set of +10 or more
        SpecularPasses,     // the chrome and metal shine of +7 or more
        PetEffects,         // the lights and particles of the pets that follow the character
        Grade15Chrome4,     // only the third pass (RENDER_CHROME4) of the pieces a +15 armor attaches to the body
        Count
    };

    bool Disabled(Feature feature);

    // An object entered one of the lists (only counted while a step is profiled).
    void CountCreation(Pool pool, int type);

    // Once per frame, before FrameProfiler clears its accumulators.
    void CapturePasses();

    // A new object did not fit in its list and will not be seen.
    void CountDrop(Pool pool);

    // True while a step measures without character shadows.
    bool ShadowsDisabled();

    // "sombrasimple" (load test): every other character gets the crowd mode's ground spot (CrowdMode::RenderBlobShadow) instead of its planar
    // shadows, whatever its tier.
    bool SimpleShadows();
    void SetDrawingOtherCharacter(bool other);
    bool PlanarShadowSkipped();

    // Handles "$copias" and "$bench"; false when the command is another one.
    bool Command(const std::wstring& command);

    // Once per frame, in every scene.
    void Update();
}
