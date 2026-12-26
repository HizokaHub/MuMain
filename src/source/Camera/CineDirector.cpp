#include "stdafx.h"
#include "Camera/CineDirector.h"

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "Engine/Object/ZzzCharacter.h"

namespace Cine
{

namespace
{
    struct Key
    {
        double time = 0.0;
        float yaw = 0.0f;
        float pitch = 0.0f;
        float distance = 1700.0f;
        float zoom = 1.0f;
        std::string focus = "hero";
    };

    using Clock = std::chrono::steady_clock;

    std::vector<Key> s_keys;
    bool s_hideInterface = false;
    std::filesystem::file_time_type s_written{};
    Clock::time_point s_start;
    Clock::time_point s_nextCheck;
    Clock::time_point s_lastFrame;
    float s_focus[3] = {};
    bool s_hasFocus = false;

    const wchar_t* ScriptPath()
    {
        static const wchar_t* path = _wgetenv(L"MU_CINE_FILE");
        return path;
    }

    void Load()
    {
        const auto path = ScriptPath();
        const auto now = Clock::now();
        if (path == nullptr || now < s_nextCheck)
            return;

        s_nextCheck = now + std::chrono::milliseconds(200);
        std::error_code error;
        const auto written = std::filesystem::last_write_time(path, error);
        if (error)
        {
            s_keys.clear();
            s_hideInterface = false;
            s_written = {};
            return;
        }

        if (written == s_written)
            return;

        s_written = written;
        s_keys.clear();
        s_hideInterface = false;
        std::ifstream file{ std::filesystem::path(path) };
        std::string line;
        while (std::getline(file, line))
        {
            if (line.rfind("ui=", 0) == 0)
            {
                s_hideInterface = line.size() > 3 && line[3] == '0';
                continue;
            }

            std::istringstream words(line);
            Key key;
            if (words >> key.time >> key.yaw >> key.pitch >> key.distance >> key.zoom >> key.focus)
                s_keys.push_back(key);
        }

        s_start = now;
    }

    // Where the focus of a key is right now. A character which isn't in sight falls back to the hero.
    bool Resolve(const std::string& focus, float out[3])
    {
        const auto comma = focus.find(',');
        if (comma != std::string::npos)
        {
            out[0] = static_cast<float>(std::atof(focus.substr(0, comma).c_str())) * TERRAIN_SCALE;
            out[1] = static_cast<float>(std::atof(focus.substr(comma + 1).c_str())) * TERRAIN_SCALE;
            out[2] = Hero != nullptr ? Hero->Object.Position[2] : 0.0f;
            return true;
        }

        const std::wstring name(focus.begin(), focus.end());
        for (int i = 0; i < MAX_CHARACTERS_CLIENT; ++i)
        {
            if (CharactersClient[i].Object.Live && name == CharactersClient[i].ID)
            {
                VectorCopy(CharactersClient[i].Object.Position, out);
                return true;
            }
        }

        if (Hero == nullptr)
            return false;

        VectorCopy(Hero->Object.Position, out);
        return true;
    }

    float Mix(float a, float b, float t)
    {
        return a + (b - a) * t;
    }
}

bool Current(Shot& shot)
{
    Load();
    if (s_keys.empty())
    {
        s_hasFocus = false;
        return false;
    }

    const auto now = Clock::now();
    const double time = std::chrono::duration<double>(now - s_start).count();
    size_t next = 0;
    while (next < s_keys.size() && s_keys[next].time <= time)
        ++next;

    const Key& from = s_keys[next == 0 ? 0 : next - 1];
    const Key& to = s_keys[next < s_keys.size() ? next : s_keys.size() - 1];
    float t = 0.0f;
    if (to.time > from.time)
        t = static_cast<float>((time - from.time) / (to.time - from.time));

    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    t = t * t * (3.0f - 2.0f * t); // eases in and out

    float a[3];
    float b[3];
    if (!Resolve(from.focus, a) || !Resolve(to.focus, b))
        return false;

    // Followed characters move in steps: the focus glides after them.
    const float frame = static_cast<float>(std::chrono::duration<double>(now - s_lastFrame).count());
    s_lastFrame = now;
    const float follow = !s_hasFocus || frame > 0.5f ? 1.0f : 1.0f - std::exp(-6.0f * frame);
    for (int i = 0; i < 3; ++i)
    {
        s_focus[i] = Mix(s_focus[i], Mix(a[i], b[i], t), follow);
        shot.focus[i] = s_focus[i];
    }

    s_hasFocus = true;
    shot.yaw = Mix(from.yaw, to.yaw, t);
    shot.pitch = Mix(from.pitch, to.pitch, t);
    shot.distance = Mix(from.distance, to.distance, t);
    shot.zoom = Mix(from.zoom, to.zoom, t);
    return true;
}

bool HideInterface()
{
    Load();
    return s_hideInterface;
}

}
