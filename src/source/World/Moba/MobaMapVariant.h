#pragma once

// Which arena the MOBA draws: the current one, or the new one (design 01, "Arena del Eclipse") when the environment
// variable MOBA_MAPA is "eclipse". The server reads the same variable (openmu-aram, MobaMapVariant.cs).

#include <cwchar>
#include <cstdlib>

namespace World::Moba
{
    inline bool IsEclipseMap()
    {
        static const bool eclipse = []
        {
            wchar_t value[16] = {};
            size_t length = 0;
            return _wgetenv_s(&length, value, L"MOBA_MAPA") == 0 && length > 0 && _wcsicmp(value, L"eclipse") == 0;
        }();
        return eclipse;
    }
}

// Path of a data file of the arena; the new arena has its own folder, and a file missing there means "nothing to load".
#define MOBA_DATA_PATH(file) (World::Moba::IsEclipseMap() ? L"Data\\World200\\Eclipse\\" file : L"Data\\World200\\" file)
