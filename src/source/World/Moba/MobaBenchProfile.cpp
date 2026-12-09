#include "stdafx.h"
#include "World/Moba/MobaBenchProfile.h"

#include "Core/Utilities/FrameProfiler.h"

#include <algorithm>
#include <array>
#include <unordered_map>
#include <vector>

namespace World::Moba::Bench::Profile
{

namespace
{
    using FP = FrameProfiler::Pass;
    using FC = FrameProfiler::Counter;

    constexpr int PASS_COUNT = static_cast<int>(FP::Count_);
    constexpr int COUNTER_COUNT = static_cast<int>(FC::Count_);
    constexpr int POOL_COUNT = static_cast<int>(Pool::Count);
    constexpr size_t TOP_TYPES = 10;

    bool s_active = false;
    int s_frames = 0;
    std::array<double, PASS_COUNT> s_cpuMs{};
    std::array<double, PASS_COUNT> s_gpuMs{};
    std::array<std::array<double, COUNTER_COUNT>, PASS_COUNT> s_counts{};
    std::array<std::unordered_map<int, long long>, POOL_COUNT> s_types;

    double PerFrame(double total)
    {
        return total / std::max(s_frames, 1);
    }

    double Total(FC counter)
    {
        double sum = 0.0;
        for (int pass = 0; pass < PASS_COUNT; ++pass)
            sum += s_counts[pass][static_cast<int>(counter)];
        return PerFrame(sum);
    }

    void WriteTimes(const std::wstring& step)
    {
        for (int pass = 0; pass < PASS_COUNT; ++pass)
        {
            const double cpu = PerFrame(s_cpuMs[pass]);
            const double gpu = PerFrame(s_gpuMs[pass]);
            const double draws = PerFrame(s_counts[pass][static_cast<int>(FC::DrawCalls)]);
            const double uploads = PerFrame(s_counts[pass][static_cast<int>(FC::BufferUpdates)]);
            if (cpu == 0.0 && gpu == 0.0 && draws == 0.0)
                continue;

            const double rebuilt = PerFrame(s_counts[pass][static_cast<int>(FC::BufferOrphans)]);
            g_ErrorReport.Write(L"[MOBA-PERF] step=%ls pass=%hs cpu=%.2f gpu=%.2f draws=%.0f uploads=%.0f rebuilt=%.0f\r\n",
                step.c_str(), FrameProfiler::kPassNames[pass], cpu, gpu, draws, uploads, rebuilt);
        }
    }

    void WriteCalls(const std::wstring& step)
    {
        g_ErrorReport.Write(
            L"[MOBA-GL] step=%ls calls=%.0f draws=%.0f uploads=%.0f programs=%.0f textures=%.0f uniforms=%.0f quadDraws=%.0f quadVertices=%.0f\r\n",
            step.c_str(), Total(FC::GLCalls), Total(FC::DrawCalls), Total(FC::BufferUpdates), Total(FC::ProgramBinds),
            Total(FC::TextureBinds), Total(FC::UniformWrites), Total(FC::IRDraws), Total(FC::IRVertices));
    }

    void WriteTypes(const std::wstring& step, Pool pool, const wchar_t* name)
    {
        const auto& types = s_types[static_cast<int>(pool)];
        std::vector<std::pair<int, long long>> top(types.begin(), types.end());
        std::sort(top.begin(), top.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
        top.resize(std::min(top.size(), TOP_TYPES));
        if (top.empty())
            return;

        std::wstring list;
        for (const auto& [type, count] : top)
        {
            wchar_t entry[48];
            swprintf_s(entry, L" %d=%.1f", type, PerFrame(static_cast<double>(count)));
            list += entry;
        }
        g_ErrorReport.Write(L"[MOBA-TYPES] step=%ls pool=%ls%ls\r\n", step.c_str(), name, list.c_str());
    }
}

void Begin()
{
    s_active = true;
    s_frames = 0;
    s_cpuMs.fill(0.0);
    s_gpuMs.fill(0.0);
    for (auto& counts : s_counts)
        counts.fill(0.0);
    for (auto& types : s_types)
        types.clear();
    FrameProfiler::g_CountersEnabled = true;
}

void AddFrame()
{
    if (!s_active)
        return;

    ++s_frames;
    for (int pass = 0; pass < PASS_COUNT; ++pass)
    {
        const FP id = static_cast<FP>(pass);
        s_cpuMs[pass] += FrameProfiler::AccumulatorMs(id);
        s_gpuMs[pass] += FrameProfiler::GpuMs(id);
        for (int counter = 0; counter < COUNTER_COUNT; ++counter)
            s_counts[pass][counter] += FrameProfiler::CounterValue(id, static_cast<FC>(counter));
    }
}

void CountCreation(Pool pool, int type)
{
    if (s_active)
        ++s_types[static_cast<int>(pool)][type];
}

void Write(const std::wstring& step)
{
    if (!s_active)
        return;

    WriteTimes(step);
    WriteCalls(step);
    WriteTypes(step, Pool::Particle, L"particles");
    WriteTypes(step, Pool::Sprite, L"sprites");
    WriteTypes(step, Pool::Joint, L"joints");
    WriteTypes(step, Pool::Effect, L"effects");
    Stop();
}

void Stop()
{
    if (!s_active)
        return;

    s_active = false;
    FrameProfiler::g_CountersEnabled = false;
}

}
