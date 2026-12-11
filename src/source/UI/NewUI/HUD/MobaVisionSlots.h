#pragma once

namespace UI::Moba::VisionSlots
{
    // Draws the icons and the charges left (refilled in the base) over the ward and sweeper boxes of the MOBA bar (slots 10 and 11); the caller draws the boxes.
    // <baseX> is the left edge of the bar, <y> the top of its boxes, in the 640x480 reference screen.
    void Render(float baseX, float y, float width, float height);
}
