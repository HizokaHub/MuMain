#pragma once

// A film camera for trailers and test recordings. It only exists when the environment variable MU_CINE_FILE names a
// script file: players don't have it. The script is read again whenever it changes, and its clock starts over.
//
//   ui=0                              hides the interface (ui=1 shows it)
//   <second> <yaw> <pitch> <distance> <zoom> <focus>
//
// yaw and pitch are degrees from the normal game view, distance is in world units (a tile is 100), zoom multiplies the
// field of view (below 1 is closer), and focus is "hero", "x,y" (a tile) or the name of a character, which is followed.
// The lines are keyframes: the camera moves smoothly from one to the next and stays at the last one.
namespace Cine
{
    struct Shot
    {
        float focus[3];
        float yaw;
        float pitch;
        float distance;
        float zoom;
    };

    // The shot of this moment, or false if there's no script.
    bool Current(Shot& shot);

    // Whether the script asks to hide the interface.
    bool HideInterface();
}
