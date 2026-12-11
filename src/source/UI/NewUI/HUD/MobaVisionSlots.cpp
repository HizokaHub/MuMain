#include "stdafx.h"
#include "UI/NewUI/HUD/MobaVisionSlots.h"

#include "Network/Server/WSclient.h"           // g_MobaWardCharges, g_MobaSweepCharges
#include "Render/Textures/ZzzOpenglUtil.h"     // RenderColor, EndRenderColor
#include "UI/NewUI/Dialogs/MobaPingArt.h"
#include "UI/NewUI/NewUICommon.h"              // SEASON3B::RenderNumber
#include "World/Moba/MobaPing.h"

namespace UI::Moba::VisionSlots
{

namespace
{
    constexpr int WARD_SLOT = 9;                 // the boxes after the nine skill slots
    constexpr int SWEEPER_SLOT = 10;
    constexpr float SLOT_STEP = 32.f;
    constexpr float ICON_WIDTH = 24.f;
    constexpr float ICON_RAISE = 0.f;            // centred in the box: the ring no longer touches the top edge of the frame
    constexpr float COUNT_RIGHT_INSET = 5.f;     // the count sits in the lower right corner, like the rank number of the skills
    constexpr float COUNT_BOTTOM_INSET = 12.f;
    constexpr float EMPTY_ICON_ALPHA = 0.35f;
    constexpr float FULL_ICON_ALPHA = 1.f;

    namespace Art = UI::Moba::PingArt;

    void DrawSlot(float slotX, float y, float width, float height, int cell, int charges)
    {
        const float cx = slotX + width * 0.5f;
        const float cy = y + height * 0.5f - ICON_RAISE;
        Art::Begin();
        Art::DrawCell(cell, cx, cy, ICON_WIDTH, 0.f, { 1.f, 1.f, 1.f }, charges > 0 ? FULL_ICON_ALPHA : EMPTY_ICON_ALPHA);
        Art::End();

        if (charges > 0)
            glColor3f(1.f, 1.f, 1.f);
        else
            glColor3f(1.f, 0.35f, 0.3f);
        SEASON3B::RenderNumber(slotX + width - COUNT_RIGHT_INSET, y + height - COUNT_BOTTOM_INSET, charges);
        glColor3f(1.f, 1.f, 1.f);
    }
}

void Render(float baseX, float y, float width, float height)
{
    // The ward is the eye of the "need vision" ping; the sweeper is the crossed-out eye of the "enemy vision" ping.
    DrawSlot(baseX + SLOT_STEP * WARD_SLOT, y, width, height, World::Moba::Ping::KIND_NEED_VISION - 1, g_MobaWardCharges);
    DrawSlot(baseX + SLOT_STEP * SWEEPER_SLOT, y, width, height, World::Moba::Ping::KIND_ENEMY_VISION - 1, g_MobaSweepCharges);
}

}
