#include "stdafx.h"
#include "World/MuNormal/DragonSlayer.h"

#include "App/Platform/Windows/Winmain.h"  // g_hFont, g_hFontBold
#include "Engine/Object/ZzzCharacter.h"    // CHARACTER
#include "Render/Effects/ZzzEffect.h"      // CreateParticleFpsChecked, CreateSprite
#include "Render/Textures/ZzzOpenglUtil.h" // rand_fps_check
#include "UI/Legacy/UIControls.h"          // g_pRenderText

#include <algorithm>
#include <vector>

extern double WorldTime;

namespace World::MuNormal::DragonSlayer
{

namespace
{
    constexpr int HEADER_LENGTH = 5;
    constexpr int ENTRY_LENGTH = 2;
    constexpr int KEY_MASK = 0x7FFF;

    // The server repeats the list every few seconds; without news for this long the title is hidden.
    constexpr double EXPIRE_MS = 15000.0;

    // The aura: a red glow on the body and embers around the feet, a few per second.
    constexpr int GLOW_EVERY_FRAMES = 3;
    constexpr int EMBER_EVERY_FRAMES = 2;
    constexpr float GLOW_HEIGHT = 70.f;
    constexpr float GLOW_SCALE = 1.4f;
    constexpr int EMBER_SPREAD = 60;       // world units around the feet
    constexpr float EMBER_SCALE = 0.5f;

    constexpr int TITLE_RED = 255;
    constexpr int TITLE_GREEN = 70;
    constexpr int TITLE_BLUE = 50;
    constexpr int TITLE_ALPHA = 255;
    constexpr int TITLE_BACKGROUND_ALPHA = 170;
    constexpr const wchar_t* TITLE_TEXT = L"\u00abCazadragones\u00bb";

    std::vector<int> s_keys;
    double s_receivedMs = 0.0;

    bool HasTitle(int key)
    {
        if (WorldTime - s_receivedMs > EXPIRE_MS)
            return false;

        return std::find(s_keys.begin(), s_keys.end(), key) != s_keys.end();
    }

    void ThrowEmber(const OBJECT* o)
    {
        vec3_t position;
        position[0] = o->Position[0] + static_cast<float>(rand() % (EMBER_SPREAD * 2) - EMBER_SPREAD);
        position[1] = o->Position[1] + static_cast<float>(rand() % (EMBER_SPREAD * 2) - EMBER_SPREAD);
        position[2] = o->Position[2];
        vec3_t angle = { 0.f, 0.f, 0.f };
        vec3_t light = { 1.f, 0.35f, 0.25f };
        CreateParticleFpsChecked(BITMAP_FIRE, position, angle, light, 0, EMBER_SCALE);
    }

    void Glow(OBJECT* o)
    {
        vec3_t position = { o->Position[0], o->Position[1], o->Position[2] + GLOW_HEIGHT };
        vec3_t red = { 0.9f, 0.1f, 0.05f };
        CreateSprite(BITMAP_LIGHT, position, GLOW_SCALE, red, o);
    }
}

void Receive(const unsigned char* ReceiveBuffer)
{
    const int length = ReceiveBuffer[1];
    if (length < HEADER_LENGTH)
        return;

    const int count = std::min<int>(ReceiveBuffer[4], (length - HEADER_LENGTH) / ENTRY_LENGTH);
    s_keys.clear();
    for (int i = 0; i < count; ++i)
    {
        const unsigned char* entry = ReceiveBuffer + HEADER_LENGTH + i * ENTRY_LENGTH;
        s_keys.push_back(((entry[0] << 8) | entry[1]) & KEY_MASK);
    }

    s_receivedMs = WorldTime;
}

void Apply(CHARACTER* c)
{
    if (s_keys.empty() || !HasTitle(c->Key))
        return;

    if (rand_fps_check(GLOW_EVERY_FRAMES))
        Glow(&c->Object);

    if (rand_fps_check(EMBER_EVERY_FRAMES))
        ThrowEmber(&c->Object);
}

void RenderTitle(const CHARACTER* owner, int x, int y, int width)
{
    if (s_keys.empty() || !HasTitle(owner->Key))
        return;

    const DWORD textColor = g_pRenderText->GetTextColor();
    const DWORD bgColor = g_pRenderText->GetBgColor();
    g_pRenderText->SetFont(g_hFontBold);
    g_pRenderText->SetBgColor(0, 0, 0, TITLE_BACKGROUND_ALPHA);
    g_pRenderText->SetTextColor(TITLE_RED, TITLE_GREEN, TITLE_BLUE, TITLE_ALPHA);
    g_pRenderText->RenderText(x + width / 2, y, TITLE_TEXT, 0, 0, RT3_SORT_CENTER);
    g_pRenderText->SetFont(g_hFont);
    g_pRenderText->SetTextColor(textColor);
    g_pRenderText->SetBgColor(bgColor);
}

}
