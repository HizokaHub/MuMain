#pragma once

#include <string>

#include "World/Moba/MobaBench.h"

// The detailed side of the load test (step flag "perfil"): averages per frame of the processor and graphics time of every
// pass, of the calls to the graphics driver, and of what is created in the effect lists, by type.
namespace World::Moba::Bench::Profile
{
    // Turns the counters of FrameProfiler on and starts adding up.
    void Begin();

    // Once per frame, before FrameProfiler clears its accumulators.
    void AddFrame();

    void CountCreation(Pool pool, int type);

    // Writes the "[MOBA-PERF]", "[MOBA-GL]" and "[MOBA-TYPES]" lines of the step and turns the counters off.
    void Write(const std::wstring& step);

    void Stop();
}
