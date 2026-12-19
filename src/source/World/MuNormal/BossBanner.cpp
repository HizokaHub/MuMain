#include "stdafx.h"
#include "World/MuNormal/BossBanner.h"

#include "UI/Legacy/UIControls.h"             // g_pRenderText
#include "App/Platform/Windows/Winmain.h"     // g_hFontBold
#include "Data/Translation/MultiLanguage.h"   // CMultiLanguage::ConvertFromUtf8
#include "Engine/Object/ZzzInterface.h"       // MouseOnWindow
#include "Engine/Object/ZzzObject.h"          // GetScreenWidth
#include "Network/Server/WSclient.h"          // SendBossBannerClick
#include "Render/Textures/ZzzOpenglUtil.h"    // RenderColor, EndRenderColor
#include "UI/NewUI/NewUICommon.h"             // SEASON3B::CheckMouseIn

#include <algorithm>

extern double WorldTime;

namespace World::MuNormal::BossBanner
{

namespace
{
    enum class State : unsigned char
    {
        Register = 1,
        Registered = 2,
        Enter = 3,
    };

    constexpr int HEADER_BYTES = 7;
    constexpr int TITLE_CHARS = 48;
    constexpr double LIFETIME_MS = 3000.0;

    // Right edge, above the middle of the 640x480 reference screen; it moves left when a window opens there.
    constexpr int WIDTH = 140;
    constexpr int HEIGHT = 58;
    constexpr int MARGIN = 6;
    constexpr int TOP = 170;
    constexpr int TITLE_Y = 6;
    constexpr int TIME_Y = 19;
    constexpr int BUTTON_X = 20;
    constexpr int BUTTON_Y = 34;
    constexpr int BUTTON_WIDTH = WIDTH - 2 * BUTTON_X;
    constexpr int BUTTON_HEIGHT = 18;
    constexpr int BUTTON_TEXT_Y = 4;

    State s_state = State::Register;
    wchar_t s_title[TITLE_CHARS] = {};
    int s_seconds = 0;
    double s_receivedMs = 0.0;
    bool s_shown = false;

    bool IsShown()
    {
        return s_shown && WorldTime - s_receivedMs < LIFETIME_MS;
    }

    int Left()
    {
        return GetScreenWidth() - WIDTH - MARGIN;
    }

    bool IsMouseOnButton()
    {
        return SEASON3B::CheckMouseIn(Left() + BUTTON_X, TOP + BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT);
    }

    void RenderBox(int x, int y, int width, int height, float red, float green, float blue, float alpha)
    {
        glColor4f(red, green, blue, alpha);
        RenderColor(static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height));
        glColor3f(1.f, 1.f, 1.f);
        EndRenderColor();
    }

    void RenderButtonBox(int left)
    {
        if (s_state == State::Registered)
        {
            RenderBox(left + BUTTON_X, TOP + BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT, 0.15f, 0.35f, 0.15f, 0.85f);
            return;
        }

        const float light = IsMouseOnButton() ? 1.f : 0.7f;
        RenderBox(left + BUTTON_X, TOP + BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT, 0.65f * light, 0.45f * light, 0.1f * light, 0.95f);
    }

    const wchar_t* ButtonText()
    {
        switch (s_state)
        {
        case State::Registered: return L"Anotado";
        case State::Enter: return L"Entrar";
        default: return L"Anotarme";
        }
    }

    void RenderTexts(int left)
    {
        const int center = left + WIDTH / 2;
        wchar_t time[32] = {};
        swprintf_s(time, s_state == State::Enter ? L"Abierto %d:%02d" : L"Aparece en %d:%02d", s_seconds / 60, s_seconds % 60);

        g_pRenderText->SetFont(g_hFontBold);
        g_pRenderText->SetBgColor(0, 0, 0, 0);
        g_pRenderText->SetTextColor(255, 214, 92, 255);
        g_pRenderText->RenderText(center, TOP + TITLE_Y, s_title, 0, 0, RT3_SORT_CENTER);
        g_pRenderText->SetTextColor(230, 230, 230, 255);
        g_pRenderText->RenderText(center, TOP + TIME_Y, time, 0, 0, RT3_SORT_CENTER);
        g_pRenderText->SetTextColor(255, 255, 255, 255);
        g_pRenderText->RenderText(center, TOP + BUTTON_Y + BUTTON_TEXT_Y, ButtonText(), 0, 0, RT3_SORT_CENTER);
    }
}

void Receive(const unsigned char* ReceiveBuffer)
{
    const int length = ReceiveBuffer[1];
    if (length < HEADER_BYTES)
        return;

    s_state = static_cast<State>(ReceiveBuffer[4]);
    s_seconds = ReceiveBuffer[5] | (ReceiveBuffer[6] << 8);

    char utf8[TITLE_CHARS * 4] = {};
    const int titleBytes = std::min(length - HEADER_BYTES, static_cast<int>(sizeof(utf8)) - 1);
    memcpy(utf8, ReceiveBuffer + HEADER_BYTES, titleBytes);
    memset(s_title, 0, sizeof(s_title));
    CMultiLanguage::ConvertFromUtf8(s_title, utf8, titleBytes);

    s_receivedMs = WorldTime;
    s_shown = true;
}

void Update()
{
    if (!IsShown() || !SEASON3B::CheckMouseIn(Left(), TOP, WIDTH, HEIGHT))
        return;

    MouseOnWindow = true;
    if (!MouseLButtonPush || s_state == State::Registered || !IsMouseOnButton())
        return;

    MouseLButtonPush = false;
    SendBossBannerClick();
}

void Render()
{
    if (!IsShown())
        return;

    const int left = Left();
    const DWORD textColor = g_pRenderText->GetTextColor();
    const DWORD bgColor = g_pRenderText->GetBgColor();

    EnableAlphaTest();
    RenderBox(left, TOP, WIDTH, HEIGHT, 0.f, 0.f, 0.f, 0.6f);
    RenderButtonBox(left);
    RenderTexts(left);

    g_pRenderText->SetTextColor(textColor);
    g_pRenderText->SetBgColor(bgColor);
}

}
