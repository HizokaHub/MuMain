#pragma once

// Which arena the MOBA draws. The server has two: map 200 (the current one) and map 201 (design 01, "Arena del
// Eclipse"). Both are drawn by the client as its world 200: EnterServerMap translates 201 and remembers which one it is.

namespace World::Moba
{
    constexpr int ARENA_WORLD = 200;          // WD_200_MOBA_ARENA
    constexpr int ECLIPSE_SERVER_MAP = 201;

    struct ArenaState { bool eclipse = false; unsigned int generation = 1; };

    inline ArenaState& Arena()
    {
        static ArenaState state;
        return state;
    }

    inline bool IsEclipseMap() { return Arena().eclipse; }

    // Changes every time the other arena is entered: whatever was read from the arena's files must be read again.
    inline unsigned int ArenaGeneration() { return Arena().generation; }

    // The client world of a map number sent by the server. arenaChanged: the world must be loaded again even if its
    // number is the same (from one arena to the other).
    inline int EnterServerMap(int serverMap, bool& arenaChanged)
    {
        arenaChanged = false;
        if (serverMap != ARENA_WORLD && serverMap != ECLIPSE_SERVER_MAP)
            return serverMap;

        const bool eclipse = serverMap == ECLIPSE_SERVER_MAP;
        if (eclipse != Arena().eclipse)
        {
            Arena().eclipse = eclipse;
            ++Arena().generation;
            arenaChanged = true;
        }

        return ARENA_WORLD;
    }
}

// Path of a data file of the arena; the new arena has its own folder, and a file missing there means "nothing to load".
#define MOBA_DATA_PATH(file) (World::Moba::IsEclipseMap() ? L"Data\\World200\\Eclipse\\" file : L"Data\\World200\\" file)
