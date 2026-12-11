#pragma once

namespace UI::Moba::VisionSlots
{
    // Draw the icon and the charges left (refilled in the green zone of the base) of the ward and of the sweeper over a slot of the MOBA bar; the caller draws the box.
    // (<x>, <y>) is the top left corner of the box and <width> x <height> its size, in the 640x480 reference screen.
    void RenderWard(float x, float y, float width, float height);
    void RenderSweeper(float x, float y, float width, float height);
}
