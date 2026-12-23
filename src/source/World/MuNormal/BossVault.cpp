#include "stdafx.h"
#include "World/MuNormal/BossVault.h"

#include "UI/Legacy/UIControls.h"             // g_pRenderText
#include "App/Platform/Windows/Winmain.h"     // g_hFontBold
#include "Engine/Object/ZzzCharacter.h"       // Hero
#include "Engine/Object/ZzzInterface.h"       // MouseOnWindow
#include "Engine/Object/ZzzObject.h"          // GetScreenWidth
#include "Network/Server/WSclient.h"          // SendBossVaultTake
#include "Render/Textures/ZzzOpenglUtil.h"    // RenderColor, EndRenderColor
#include "UI/NewUI/NewUICommon.h"             // SEASON3B::CheckMouseIn

#include <algorithm>
#include <string>
#include <vector>

extern double WorldTime;

namespace World::MuNormal::BossVault
{

namespace
{
    constexpr int HEADER_BYTES = 7;
    constexpr int ENTRY_BYTES = 6;
    constexpr unsigned char TAKE_ALL = 0xFF;

    // A second click right after the first one would take the prize which moved up into its place.
    constexpr double CLICK_PAUSE_MS = 500.0;

    // Centre of the 640x480 reference screen.
    constexpr int WIDTH = 230;
    constexpr int TOP = 80;
    constexpr int ROWS = 10;
    constexpr int ROW_HEIGHT = 18;
    constexpr int TITLE_HEIGHT = 20;
    constexpr int FOOTER_HEIGHT = 26;
    constexpr int HEIGHT = TITLE_HEIGHT + ROWS * ROW_HEIGHT + FOOTER_HEIGHT;
    constexpr int PADDING = 6;
    constexpr int TEXT_Y = 4;
    constexpr int BUTTON_HEIGHT = 14;
    constexpr int TAKE_WIDTH = 40;
    constexpr int CLOSE_WIDTH = 16;
    constexpr int PAGE_WIDTH = 18;
    constexpr int ALL_WIDTH = 70;

    struct Prize
    {
        std::wstring label;
    };

    struct Box
    {
        int x;
        int y;
        int width;
        int height;
    };

    std::vector<Prize> s_prizes;
    int s_total = 0;
    int s_page = 0;
    bool s_shown = false;
    double s_clickedMs = 0.0;
    wchar_t s_owner[MAX_USERNAME_SIZE + 1] = {};

    bool IsShown()
    {
        // Another character (after going back to the selection) does not see the window of the last one.
        return s_shown && Hero != nullptr && wcscmp(Hero->ID, s_owner) == 0;
    }

    int Left()
    {
        return (static_cast<int>(GetScreenWidth()) - WIDTH) / 2;
    }

    int PageCount()
    {
        return std::max(1, (static_cast<int>(s_prizes.size()) + ROWS - 1) / ROWS);
    }

    Box CloseButton()
    {
        return { Left() + WIDTH - CLOSE_WIDTH - 3, TOP + 3, CLOSE_WIDTH, BUTTON_HEIGHT };
    }

    Box TakeButton(int row)
    {
        return { Left() + WIDTH - TAKE_WIDTH - PADDING, TOP + TITLE_HEIGHT + row * ROW_HEIGHT + 2, TAKE_WIDTH, BUTTON_HEIGHT };
    }

    int FooterY()
    {
        return TOP + TITLE_HEIGHT + ROWS * ROW_HEIGHT + 6;
    }

    Box PreviousButton()
    {
        return { Left() + PADDING, FooterY(), PAGE_WIDTH, BUTTON_HEIGHT };
    }

    Box NextButton()
    {
        return { Left() + PADDING + PAGE_WIDTH + 34, FooterY(), PAGE_WIDTH, BUTTON_HEIGHT };
    }

    Box AllButton()
    {
        return { Left() + WIDTH - ALL_WIDTH - PADDING, FooterY(), ALL_WIDTH, BUTTON_HEIGHT };
    }

    bool IsMouseOn(const Box& box)
    {
        return SEASON3B::CheckMouseIn(box.x, box.y, box.width, box.height);
    }

    std::wstring LabelOf(int group, int number, int level, int hours)
    {
        const int type = group * MAX_ITEM_INDEX + number;
        std::wstring label = type >= 0 && type < MAX_ITEM ? ItemAttribute[type].Name : L"?";
        if (level > 0)
            label += L" +" + std::to_wstring(level);
        if (hours > 0)
            label += L" (" + std::to_wstring(hours) + L" h)";
        return label;
    }

    void Take(unsigned char index)
    {
        if (WorldTime - s_clickedMs < CLICK_PAUSE_MS)
            return;

        s_clickedMs = WorldTime;
        SendBossVaultTake(index);
    }

    void Click()
    {
        if (IsMouseOn(CloseButton()))
        {
            s_shown = false;
            return;
        }

        if (IsMouseOn(PreviousButton()))
            s_page = std::max(0, s_page - 1);
        else if (IsMouseOn(NextButton()))
            s_page = std::min(PageCount() - 1, s_page + 1);
        else if (IsMouseOn(AllButton()) && !s_prizes.empty())
            Take(TAKE_ALL);

        const int first = s_page * ROWS;
        for (int row = 0; row < ROWS && first + row < static_cast<int>(s_prizes.size()); ++row)
        {
            if (IsMouseOn(TakeButton(row)))
                Take(static_cast<unsigned char>(first + row));
        }
    }

    void RenderBox(const Box& box, float red, float green, float blue, float alpha)
    {
        glColor4f(red, green, blue, alpha);
        RenderColor(static_cast<float>(box.x), static_cast<float>(box.y), static_cast<float>(box.width), static_cast<float>(box.height));
        glColor3f(1.f, 1.f, 1.f);
        EndRenderColor();
    }

    void RenderButtonBox(const Box& box)
    {
        const float light = IsMouseOn(box) ? 1.f : 0.7f;
        RenderBox(box, 0.65f * light, 0.45f * light, 0.1f * light, 0.95f);
    }

    void RenderBoxes(int first)
    {
        RenderBox({ Left(), TOP, WIDTH, HEIGHT }, 0.f, 0.f, 0.f, 0.8f);
        RenderButtonBox(CloseButton());
        for (int row = 0; row < ROWS && first + row < static_cast<int>(s_prizes.size()); ++row)
            RenderButtonBox(TakeButton(row));

        if (PageCount() > 1)
        {
            RenderButtonBox(PreviousButton());
            RenderButtonBox(NextButton());
        }

        if (!s_prizes.empty())
            RenderButtonBox(AllButton());
    }

    void RenderCentered(const Box& box, const wchar_t* text)
    {
        g_pRenderText->RenderText(box.x + box.width / 2, box.y + 2, text, 0, 0, RT3_SORT_CENTER);
    }

    void RenderTexts(int first)
    {
        g_pRenderText->SetFont(g_hFontBold);
        g_pRenderText->SetBgColor(0, 0, 0, 0);
        g_pRenderText->SetTextColor(255, 214, 92, 255);
        wchar_t title[48] = {};
        swprintf_s(title, L"Ba\u00fal de premios (%d)", s_total);
        g_pRenderText->RenderText(Left() + WIDTH / 2, TOP + 6, title, 0, 0, RT3_SORT_CENTER);

        g_pRenderText->SetTextColor(255, 255, 255, 255);
        RenderCentered(CloseButton(), L"X");
        for (int row = 0; row < ROWS && first + row < static_cast<int>(s_prizes.size()); ++row)
        {
            const int y = TOP + TITLE_HEIGHT + row * ROW_HEIGHT + TEXT_Y;
            g_pRenderText->RenderText(Left() + PADDING, y, s_prizes[first + row].label.c_str());
            RenderCentered(TakeButton(row), L"Sacar");
        }

        if (s_prizes.empty())
        {
            g_pRenderText->RenderText(Left() + WIDTH / 2, TOP + TITLE_HEIGHT + TEXT_Y, L"No hay premios esperando.", 0, 0, RT3_SORT_CENTER);
            return;
        }

        RenderCentered(AllButton(), L"Sacar todo");
        if (PageCount() > 1)
        {
            wchar_t page[16] = {};
            swprintf_s(page, L"%d/%d", s_page + 1, PageCount());
            RenderCentered(PreviousButton(), L"<");
            RenderCentered(NextButton(), L">");
            g_pRenderText->RenderText(Left() + PADDING + PAGE_WIDTH + 17, FooterY() + 2, page, 0, 0, RT3_SORT_CENTER);
        }
    }
}

void Receive(const unsigned char* ReceiveBuffer)
{
    const int length = ReceiveBuffer[1];
    if (length < HEADER_BYTES || Hero == nullptr)
        return;

    const int count = ReceiveBuffer[6];
    if (length < HEADER_BYTES + count * ENTRY_BYTES)
        return;

    s_total = ReceiveBuffer[4] | (ReceiveBuffer[5] << 8);
    s_prizes.clear();
    for (int i = 0; i < count; ++i)
    {
        const unsigned char* data = ReceiveBuffer + HEADER_BYTES + i * ENTRY_BYTES;
        s_prizes.push_back({ LabelOf(data[0], data[1] | (data[2] << 8), data[3], data[4] | (data[5] << 8)) });
    }

    s_page = std::min(s_page, PageCount() - 1);
    wcscpy_s(s_owner, Hero->ID);
    s_shown = true;
}

void Update()
{
    if (!IsShown() || !SEASON3B::CheckMouseIn(Left(), TOP, WIDTH, HEIGHT))
        return;

    MouseOnWindow = true;
    if (!MouseLButtonPush)
        return;

    MouseLButtonPush = false;
    Click();
}

bool Close()
{
    const bool wasShown = IsShown();
    s_shown = false;
    return wasShown;
}

void Render()
{
    if (!IsShown())
        return;

    const int first = s_page * ROWS;
    const DWORD textColor = g_pRenderText->GetTextColor();
    const DWORD bgColor = g_pRenderText->GetBgColor();

    EnableAlphaTest();
    RenderBoxes(first);
    RenderTexts(first);

    g_pRenderText->SetTextColor(textColor);
    g_pRenderText->SetBgColor(bgColor);
}

}
