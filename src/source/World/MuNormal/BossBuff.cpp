#include "stdafx.h"
#include "World/MuNormal/BossBuff.h"

#include "UI/Legacy/UIControls.h"          // g_pRenderText
#include "App/Platform/Windows/Winmain.h"  // g_hFont, g_hFontBold
#include "Render/Textures/ZzzOpenglUtil.h" // RenderColor, EndRenderColor
#include "UI/NewUI/NewUICommon.h"          // SEASON3B::CheckMouseIn

extern double WorldTime;

namespace World::MuNormal::BossBuff
{

namespace
{
    constexpr int PACKET_LENGTH = 6;
    // The server sends the time every ten seconds; without news for this long the icon goes away.
    constexpr double LIFETIME_MS = 25000.0;

    constexpr int WIDTH = 20;
    constexpr int HEIGHT = 28;
    constexpr int TOOLTIP_TOP = 32;

    // A shield with the three heads of the Hydra, one letter per point of the 640x480 reference screen:
    // G gold border, B blue field, V green of the heads and necks, R red eyes.
    constexpr const char* SHIELD[HEIGHT] = {
        "GGGGGGGGGGGGGGGGGGGG",
        "GBBBBBBBBBBBBBBBBBBG",
        "GBBBBBBBVVVVBBBBBBBG",
        "GBBBBBBVRVVRVBBBBBBG",
        "GBBBBBBVVVVVVBBBBBBG",
        "GBBBBBBBVVVVBBBBBBBG",
        "GBVVVBBBBVVBBBBVVVBG",
        "GVRVVVBBBVVBBBVVVRVG",
        "GVVVVVBBBVVBBBVVVVVG",
        "GBVVVVBBBVVBBBVVVVBG",
        "GBBBVVBBBVVBBBVVBBBG",
        "GBBBVVBBBVVBBBVVBBBG",
        "GBBBBVVBBVVBBVVBBBBG",
        "GBBBBBVVBVVBVVBBBBBG",
        "GBBBBBBVVVVVVBBBBBBG",
        "GBBBBBBBVVVVBBBBBBBG",
        "GBBBBBBVVVVVVBBBBBBG",
        "GBBBBBBVVVVVVBBBBBBG",
        "GBBBBBBBBBBBBBBBBBBG",
        "GGBBBBBBBBBBBBBBBBGG",
        ".GBBBBBBBBBBBBBBBBG.",
        ".GGBBBBBBBBBBBBBBGG.",
        "..GGBBBBBBBBBBBBGG..",
        "...GGBBBBBBBBBBGG...",
        "....GGBBBBBBBBGG....",
        "......GGBBBBGG......",
        "........GGGG........",
        ".........GG.........",
    };

    int s_seconds = 0;
    double s_receivedMs = 0.0;

    int Left()
    {
        const double passed = WorldTime - s_receivedMs;
        if (s_seconds <= 0 || passed >= LIFETIME_MS)
            return 0;

        const int left = s_seconds - static_cast<int>(passed / 1000.0);
        return left > 0 ? left : 0;
    }

    void SetColor(char point)
    {
        switch (point)
        {
        case 'G': glColor4f(0.85f, 0.68f, 0.25f, 1.f); break;
        case 'V': glColor4f(0.30f, 0.78f, 0.38f, 1.f); break;
        case 'R': glColor4f(0.95f, 0.20f, 0.12f, 1.f); break;
        default: glColor4f(0.07f, 0.14f, 0.30f, 0.95f); break;
        }
    }

    // Points of the same color next to each other are drawn as one box.
    void RenderRow(const char* row, float x, float y)
    {
        int start = 0;
        for (int i = 1; i <= WIDTH; ++i)
        {
            if (i < WIDTH && row[i] == row[start])
                continue;

            if (row[start] != '.')
            {
                SetColor(row[start]);
                RenderColor(x + static_cast<float>(start), y, static_cast<float>(i - start), 1.f);
            }

            start = i;
        }
    }
}

void Receive(const unsigned char* ReceiveBuffer)
{
    if (ReceiveBuffer[1] < PACKET_LENGTH)
        return;

    s_seconds = (ReceiveBuffer[4] << 8) | ReceiveBuffer[5];
    s_receivedMs = WorldTime;
}

void RenderIcon(float x, float y)
{
    const int left = Left();
    if (left <= 0)
        return;

    EnableAlphaTest();
    for (int row = 0; row < HEIGHT; ++row)
        RenderRow(SHIELD[row], x, y + static_cast<float>(row));

    glColor3f(1.f, 1.f, 1.f);
    EndRenderColor();

    // The minutes over the lower half of the shield; the last minute in seconds.
    wchar_t time[16] = {};
    swprintf_s(time, left >= 60 ? L"%dm" : L"%ds", left >= 60 ? (left + 59) / 60 : left);
    const DWORD textColor = g_pRenderText->GetTextColor();
    const DWORD bgColor = g_pRenderText->GetBgColor();
    g_pRenderText->SetFont(g_hFont);
    g_pRenderText->SetBgColor(0, 0, 0, 0);
    g_pRenderText->SetTextColor(255, 255, 255, 255);
    g_pRenderText->RenderText(static_cast<int>(x) + WIDTH / 2, static_cast<int>(y) + 18, time, 0, 0, RT3_SORT_CENTER);
    g_pRenderText->SetTextColor(textColor);
    g_pRenderText->SetBgColor(bgColor);
    EnableAlphaTest();
    glColor4f(1.f, 1.f, 1.f, 1.f);
}

void RenderTooltip(float x, float y)
{
    if (!IsMouseOn(x, y))
        return;

    const int left = Left();
    wchar_t time[32] = {};
    swprintf_s(time, L"Quedan %d:%02d", left / 60, left % 60);

    const DWORD textColor = g_pRenderText->GetTextColor();
    const DWORD bgColor = g_pRenderText->GetBgColor();
    const int center = static_cast<int>(x) + WIDTH / 2;
    const int top = static_cast<int>(y) + TOOLTIP_TOP;
    g_pRenderText->SetFont(g_hFontBold);
    g_pRenderText->SetBgColor(0, 0, 0, 200);
    g_pRenderText->SetTextColor(255, 214, 92, 255);
    g_pRenderText->RenderText(center, top, L"Defensa de la Hydra", 0, 0, RT3_SORT_CENTER);
    g_pRenderText->SetTextColor(255, 255, 255, 255);
    g_pRenderText->RenderText(center, top + 11, L"Recibes 10 % menos de da\u00f1o", 0, 0, RT3_SORT_CENTER);
    g_pRenderText->RenderText(center, top + 22, time, 0, 0, RT3_SORT_CENTER);
    g_pRenderText->SetTextColor(textColor);
    g_pRenderText->SetBgColor(bgColor);
}

bool IsMouseOn(float x, float y)
{
    return Left() > 0 && SEASON3B::CheckMouseIn(x, y, WIDTH, HEIGHT);
}

}
