//////////////////////////////////////////////////////////////////////
// NewUIMainFrameWindow.cpp: implementation of the CNewUIMainFrameWindow class.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "UI/NewUI/NPCs/MobaShopPanel.h"
#include <algorithm>
#include "I18N/All.h"

#include "UI/NewUI/HUD/NewUIMainFrameWindow.h"	// self
#include "UI/NewUI/Options/NewUIOptionWindow.h"
#include "UI/NewUI/NewUISystem.h"
#include "UI/Widgets/UIBaseDef.h"
#include "Audio/DSPlaySound.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Render/Models/ZzzBMD.h"
#include "Render/Textures/ZzzOpenglUtil.h"   // WorldTime (MOBA skill cooldown sweep)
#include "Engine/Object/ZzzObject.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInterface.h"
#include "Engine/Object/ZzzInventory.h"
#include "UI/NewUI/Inventory/NewUIInventoryCtrl.h"   // g_pPickedItem (drag onto Q/W/E/R)
#include "UI/NewUI/Inventory/NewUIMyInventory.h"      // CNewUIMyInventory::CanRegisterItemHotKey

#include "GameLogic/Items/CSItemOption.h"
#include "GameLogic/Events/CSChaosCastle.h"
#include "World/MapInfra/MapManager.h"
#include "Character/CharacterManager.h"
#include "GameLogic/Skills/SkillManager.h"
#include "UI/NewUI/HUD/Skills/SkillTooltip.h"
#include "UI/NewUI/HUD/Skills/MobaSkillBarMemory.h"
#include "Network/Server/WSclient.h" // g_MobaLevel / g_MobaExp (MOBA HUD exp bar)
#include "World/Moba/MobaGoldenDots.h"   // golden monsters alive (scoreboard counter)
#include "UI/NewUI/Dialogs/MobaPetHud.h"   // CMobaPetHud::ReservedHeight (the skill window moves over the pet badges)
#include "World/Moba/MobaSummon.h"   // the keys 1 and 2 cast the skills of the Elf's creature while she commands it
#include "UI/NewUI/HUD/MobaVisionSlots.h"   // ward and sweeper icons of the MOBA bar
#include "UI/NewUI/HUD/MobaBarSlots.h"       // the 17 slots of the MOBA bar
#include "World/Moba/MobaPuppet.h"   // control of a disconnected teammate: Ctrl tap and number keys
#include "UI/Legacy/UIControls.h"    // g_pRenderText (MOBA TAB scoreboard)
#include "App/Platform/Windows/Winmain.h" // g_hFontBold
#include "Core/Time/CTimCheck.h"
#include "GameLogic/Social/MonkSystem.h"

#ifdef PBG_ADD_INGAMESHOP_UI_MAINFRAME
#include "GameShop/InGameShopSystem.h"
#endif //PBG_ADD_INGAMESHOP_UI_MAINFRAME

namespace
{
    UI::Skills::MobaSkillBarMemory s_mobaSkillBarMemory;   // outlives the reconnect, which empties the bar
    bool s_mobaBarFilled = false;                          // the default MOBA bar is filled once per emptied bar
}

SEASON3B::CNewUIMainFrameWindow::CNewUIMainFrameWindow()
{
    m_bExpEffect = false;
    m_dwExpEffectTime = 0;
    m_dwPreExp = 0;
    m_dwGetExp = 0;
    m_bButtonBlink = false;
}

SEASON3B::CNewUIMainFrameWindow::~CNewUIMainFrameWindow()
{
    Release();
}

void SEASON3B::CNewUIMainFrameWindow::LoadImages()
{
    LoadBitmap(L"Interface\\newui_menu01.jpg", IMAGE_MENU_1, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_menu02.jpg", IMAGE_MENU_2, GL_LINEAR);
    LoadBitmap(L"Interface\\partCharge1\\newui_menu03.jpg", IMAGE_MENU_3, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_menu02-03.jpg", IMAGE_MENU_2_1, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_menu_blue.jpg", IMAGE_GAUGE_BLUE, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_menu_green.jpg", IMAGE_GAUGE_GREEN, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_menu_red.jpg", IMAGE_GAUGE_RED, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_menu_ag.jpg", IMAGE_GAUGE_AG, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_menu_sd.jpg", IMAGE_GAUGE_SD, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_exbar.jpg", IMAGE_GAUGE_EXBAR, GL_LINEAR);
    LoadBitmap(L"Interface\\Exbar_Master.jpg", IMAGE_MASTER_GAUGE_BAR, GL_LINEAR);
    LoadBitmap(L"Interface\\partCharge1\\newui_menu_Bt05.jpg", IMAGE_MENU_BTN_CSHOP, GL_LINEAR, GL_CLAMP_TO_EDGE);
    LoadBitmap(L"Interface\\partCharge1\\newui_menu_Bt01.jpg", IMAGE_MENU_BTN_CHAINFO, GL_LINEAR, GL_CLAMP_TO_EDGE);
    LoadBitmap(L"Interface\\partCharge1\\newui_menu_Bt02.jpg", IMAGE_MENU_BTN_MYINVEN, GL_LINEAR, GL_CLAMP_TO_EDGE);
    LoadBitmap(L"Interface\\partCharge1\\newui_menu_Bt03.jpg", IMAGE_MENU_BTN_FRIEND, GL_LINEAR, GL_CLAMP_TO_EDGE);
    LoadBitmap(L"Interface\\partCharge1\\newui_menu_Bt04.jpg", IMAGE_MENU_BTN_WINDOW, GL_LINEAR, GL_CLAMP_TO_EDGE);
}

void SEASON3B::CNewUIMainFrameWindow::UnloadImages()
{
    DeleteBitmap(IMAGE_MENU_1);
    DeleteBitmap(IMAGE_MENU_2);
    DeleteBitmap(IMAGE_MENU_3);
    DeleteBitmap(IMAGE_MENU_2_1);
    DeleteBitmap(IMAGE_GAUGE_BLUE);
    DeleteBitmap(IMAGE_GAUGE_GREEN);
    DeleteBitmap(IMAGE_GAUGE_RED);
    DeleteBitmap(IMAGE_GAUGE_AG);
    DeleteBitmap(IMAGE_GAUGE_SD);
    DeleteBitmap(IMAGE_GAUGE_EXBAR);
    DeleteBitmap(IMAGE_MENU_BTN_CHAINFO);
    DeleteBitmap(IMAGE_MENU_BTN_MYINVEN);
    DeleteBitmap(IMAGE_MENU_BTN_FRIEND);
    DeleteBitmap(IMAGE_MENU_BTN_WINDOW);
}

bool SEASON3B::CNewUIMainFrameWindow::Create(CNewUIManager* pNewUIMng, CNewUI3DRenderMng* pNewUI3DRenderMng)
{
    if (NULL == pNewUIMng || NULL == pNewUI3DRenderMng)
        return false;

    m_pNewUIMng = pNewUIMng;
    m_pNewUIMng->AddUIObj(SEASON3B::INTERFACE_MAINFRAME, this);

    m_pNewUI3DRenderMng = pNewUI3DRenderMng;
    m_pNewUI3DRenderMng->Add3DRenderObj(this, ITEMHOTKEYNUMBER_CAMERA_Z_ORDER);

    LoadImages();

    SetButtonInfo();

    Show(true);

    return true;
}

void SEASON3B::CNewUIMainFrameWindow::SetButtonInfo()
{
    int x_Next = 489;
    int y_Next = REFERENCE_HEIGHT - 51;
    int x_Add = 30;
    int y_Add = 41;
    m_BtnCShop.ChangeTextBackColor(RGBA(255, 255, 255, 0));
    m_BtnCShop.ChangeButtonImgState(true, IMAGE_MENU_BTN_CSHOP, true);
    m_BtnCShop.ChangeButtonInfo(x_Next, y_Next, x_Add, y_Add);
    x_Next += x_Add;
    m_BtnCShop.ChangeImgColor(BUTTON_STATE_UP, RGBA(255, 255, 255, 255));
    m_BtnCShop.ChangeImgColor(BUTTON_STATE_DOWN, RGBA(255, 255, 255, 255));
    m_BtnCShop.ChangeToolTipText(&I18N::Game::MUItemShopX, true);

    m_BtnChaInfo.ChangeTextBackColor(RGBA(255, 255, 255, 0));
    m_BtnChaInfo.ChangeButtonImgState(true, IMAGE_MENU_BTN_CHAINFO, true);
    m_BtnChaInfo.ChangeButtonInfo(x_Next, y_Next, x_Add, y_Add);
    x_Next += x_Add;
    m_BtnChaInfo.ChangeImgColor(BUTTON_STATE_UP, RGBA(255, 255, 255, 255));
    m_BtnChaInfo.ChangeImgColor(BUTTON_STATE_DOWN, RGBA(255, 255, 255, 255));
    m_BtnChaInfo.ChangeToolTipText(&I18N::Game::CharacterC, true);

    m_BtnMyInven.ChangeTextBackColor(RGBA(255, 255, 255, 0));
    m_BtnMyInven.ChangeButtonImgState(true, IMAGE_MENU_BTN_MYINVEN, true);
    m_BtnMyInven.ChangeButtonInfo(x_Next, y_Next, x_Add, y_Add);
    x_Next += x_Add;
    m_BtnMyInven.ChangeImgColor(BUTTON_STATE_UP, RGBA(255, 255, 255, 255));
    m_BtnMyInven.ChangeImgColor(BUTTON_STATE_DOWN, RGBA(255, 255, 255, 255));
    m_BtnMyInven.ChangeToolTipText(&I18N::Game::InventoryIV, true);

    m_BtnFriend.ChangeTextBackColor(RGBA(255, 255, 255, 0));
    m_BtnFriend.ChangeButtonImgState(true, IMAGE_MENU_BTN_FRIEND, true);
    m_BtnFriend.ChangeButtonInfo(x_Next, y_Next, x_Add, y_Add);
    x_Next += x_Add;
    m_BtnFriend.ChangeImgColor(BUTTON_STATE_UP, RGBA(255, 255, 255, 255));
    m_BtnFriend.ChangeImgColor(BUTTON_STATE_DOWN, RGBA(255, 255, 255, 255));
    m_BtnFriend.ChangeToolTipText(&I18N::Game::FriendF, true);

    m_BtnWindow.ChangeTextBackColor(RGBA(255, 255, 255, 0));
    m_BtnWindow.ChangeButtonImgState(true, IMAGE_MENU_BTN_WINDOW, true);
    m_BtnWindow.ChangeButtonInfo(x_Next, y_Next, x_Add, y_Add);
    m_BtnWindow.ChangeImgColor(BUTTON_STATE_UP, RGBA(255, 255, 255, 255));
    m_BtnWindow.ChangeImgColor(BUTTON_STATE_DOWN, RGBA(255, 255, 255, 255));
    m_BtnWindow.ChangeToolTipText(&I18N::Game::MenuU, true);
}

void SEASON3B::CNewUIMainFrameWindow::Release()
{
    UnloadImages();

    if (m_pNewUI3DRenderMng)
    {
        m_pNewUI3DRenderMng->Remove3DRenderObj(this);
        m_pNewUI3DRenderMng = NULL;
    }

    if (m_pNewUIMng)
    {
        m_pNewUIMng->RemoveUIObj(this);
        m_pNewUIMng = NULL;
    }
}

// MOBA TAB scoreboard: a League-style panel with every champion's level and K/D/A,
// shown while TAB is held during a match. Data comes from packet C1 D5 05.
static const wchar_t* MobaClassTag(BYTE classNumber)
{
    switch (classNumber)
    {
    case 0: return L"DW";  case 2: return L"SM";  case 3: return L"GM";
    case 4: return L"DK";  case 6: return L"BK";  case 7: return L"BM";
    case 8: return L"FE";  case 10: return L"ME"; case 11: return L"HE";
    case 12: return L"MG"; case 13: return L"DM";
    case 16: return L"DL"; case 17: return L"LE";
    case 20: return L"SUM"; case 22: return L"BS"; case 23: return L"DIM";
    case 24: return L"RF"; case 25: return L"FM";
    default: return L"?";
    }
}

// The last line of the scoreboard while the golden invasion lasts: how many golden monsters are alive and how many of them are dragon-class.
static void RenderMobaGoldenCounter(float x, float y)
{
    const int alive = static_cast<int>(World::Moba::GoldenDots::Get().size());
    if (alive <= 0)
        return;

    wchar_t line[96];
    swprintf(line, std::size(line), L"Dorados vivos: %d   (grandes y dragones: %d)", alive, World::Moba::GoldenDots::BigCount());
    g_pRenderText->SetTextColor(255, 205, 70, 255);
    g_pRenderText->RenderText(static_cast<int>(x), static_cast<int>(y), line, 0, 0, RT3_SORT_LEFT);
}

// The inhibitors that are down, read from the minimap feed (kind 5; the 'recalling' bit = down, the hp byte = seconds left / 2): one line on the scoreboard.
static void RenderMobaInhibitorLine(float x, float y)
{
    constexpr BYTE INHIBITOR_KIND = 5;
    constexpr int SECONDS_PER_HP_UNIT = 2;
    int ownDown = 0, enemyDown = 0, ownSoonest = 0;
    for (int i = 0; i < g_MobaMinimapCount; ++i)
    {
        const MobaMinimapEntry& e = g_MobaMinimap[i];
        if (e.kind != INHIBITOR_KIND || !e.recalling)
            continue;

        if (e.team == g_MyMobaTeam)
        {
            const int seconds = e.hp * SECONDS_PER_HP_UNIT;
            ownSoonest = ownDown == 0 ? seconds : std::min(ownSoonest, seconds);
            ++ownDown;
        }
        else
        {
            ++enemyDown;
        }
    }
    if (ownDown == 0 && enemyDown == 0)
        return;

    wchar_t line[128];
    if (ownDown > 0)
        swprintf(line, std::size(line), L"Inhibidores ca\u00eddos: tuyos %d (vuelve en %d:%02d)   rivales %d", ownDown, ownSoonest / 60, ownSoonest % 60, enemyDown);
    else
        swprintf(line, std::size(line), L"Inhibidores ca\u00eddos: tuyos 0   rivales %d", enemyDown);
    g_pRenderText->SetTextColor(255, 150, 215, 255);
    g_pRenderText->RenderText(static_cast<int>(x), static_cast<int>(y), line, 0, 0, RT3_SORT_LEFT);
}

static void RenderMobaScoreboard()
{
    if (g_MobaLevel <= 0 || g_MobaScoreboardCount <= 0)
        return;
    if ((GetAsyncKeyState(VK_TAB) & 0x8000) == 0)
        return;
    if ((WorldTime - g_MobaScoreboardTime) > 5000.0)
        return;

    const float rowH = 18.f;
    const float w = 420.f;
    const float h = 44.f + (g_MobaScoreboardCount + 2) * rowH;
    const float x = (REFERENCE_WIDTH - w) * 0.5f;
    const float y = 70.f;

    glColor4f(0.f, 0.f, 0.f, 0.78f);
    RenderColor(x, y, w, h);
    glColor3f(1.f, 1.f, 1.f);
    EndRenderColor();

    g_pRenderText->SetFont(g_hFontBold);
    g_pRenderText->SetBgColor(0, 0, 0, 0);
    g_pRenderText->SetTextColor(255, 225, 150, 255);
    g_pRenderText->RenderText((int)(x + w * 0.5f), (int)(y + 8.f), L"MARCADOR  (TAB)", 0, 0, RT3_SORT_CENTER);

    g_pRenderText->SetTextColor(180, 200, 220, 255);
    g_pRenderText->RenderText((int)(x + 14.f), (int)(y + 28.f), L"Campeon", 0, 0, RT3_SORT_LEFT);
    g_pRenderText->RenderText((int)(x + 210.f), (int)(y + 28.f), L"Nv", 0, 0, RT3_SORT_LEFT);
    g_pRenderText->RenderText((int)(x + 270.f), (int)(y + 28.f), L"K / D / A", 0, 0, RT3_SORT_LEFT);

    float ry = y + 44.f;
    for (int i = 0; i < g_MobaScoreboardCount && i < MOBA_MAX_SCORE_ROWS; ++i)
    {
        const MobaScoreRow& r = g_MobaScoreboard[i];
        const bool blue = (r.team == 1);
        if (blue) g_pRenderText->SetTextColor(120, 170, 255, 255);
        else      g_pRenderText->SetTextColor(255, 130, 120, 255);

        wchar_t wname[24];
        MultiByteToWideChar(CP_UTF8, 0, r.name, -1, wname, 24);

        wchar_t line[64];
        swprintf(line, 64, L"%-12s  %s", wname, MobaClassTag(r.classNumber));
        g_pRenderText->RenderText((int)(x + 14.f), (int)ry, line, 0, 0, RT3_SORT_LEFT);

        swprintf(line, 16, L"%d", r.level);
        g_pRenderText->RenderText((int)(x + 210.f), (int)ry, line, 0, 0, RT3_SORT_LEFT);

        swprintf(line, 32, L"%d / %d / %d", r.kills, r.deaths, r.assists);
        g_pRenderText->RenderText((int)(x + 270.f), (int)ry, line, 0, 0, RT3_SORT_LEFT);

        ry += rowH;
    }

    RenderMobaInhibitorLine(x + 14.f, ry);
    RenderMobaGoldenCounter(x + 14.f, ry + rowH);
    g_pRenderText->SetTextColor(255, 255, 255, 255);
}

// The commander's RTS view hides this whole frame (it is the hero HUD), but the TAB scoreboard (KDA, inhibitors down, golden
// monsters alive) is match information, not hero information: the commander window draws it through here.
void RenderMobaScoreboardOverlay()
{
    EnableAlphaTest();
    RenderMobaScoreboard();
    DisableAlphaBlend();
}

// MOBA recall / teleport channel: a bar over the bottom HUD that fills while the server channels.
// Fountains: holding F next to one channels its capture (C1 D5 0F on, repeated every 0.5 s while held, off on release).
// Whether the hero is close enough to a fountain or a jungle totem to capture it (the key F is then the capture, not a bar slot).
static bool IsNearMobaFountain()
{
    if (g_MobaLevel <= 0 || Hero == NULL)
        return false;

    for (int i = 0; i < MOBA_FOUNTAIN_COUNT; ++i)
    {
        const float dx = (float)Hero->PositionX - (float)g_MobaFountains[i][0];
        const float dy = (float)Hero->PositionY - (float)g_MobaFountains[i][1];
        if (dx * dx + dy * dy <= 6.5f * 6.5f)   // the server needs 5.5 tiles
            return true;
    }
    for (int k = 0; k < MOBA_TOTEM_COUNT; ++k)
    {
        const float dx = (float)Hero->PositionX - (float)g_MobaTotems[k][0];
        const float dy = (float)Hero->PositionY - (float)g_MobaTotems[k][1];
        if (dx * dx + dy * dy <= 6.5f * 6.5f)
            return true;
    }
    return false;
}

static void UpdateMobaFountainKey()
{
    static bool s_held = false;
    static double s_lastSend = 0.0;

    const bool inReach = IsNearMobaFountain();

    // The window is an SDL one, so g_hWnd is not reliable: ask whether the foreground window belongs to this process.
    bool processInForeground = false;
    if (HWND foreground = GetForegroundWindow())
    {
        DWORD pid = 0;
        GetWindowThreadProcessId(foreground, &pid);
        processInForeground = pid == GetCurrentProcessId();
    }

    const bool held = inReach && (GetAsyncKeyState('F') & 0x8000) != 0 && processInForeground
        && !g_pChatInputBox->HaveFocus();
    if (held && (!s_held || WorldTime - s_lastSend > 500.0))
    {
        if (!s_held)
            g_ErrorReport.Write(L"[MOBA] fountain key F down near a fountain: sending C1 D5 0F\r\n");
        SendMobaFountainKey(true);
        s_lastSend = WorldTime;
    }
    else if (!held && s_held)
    {
        g_ErrorReport.Write(L"[MOBA] fountain key F released\r\n");
        SendMobaFountainKey(false);
    }
    s_held = held;
}

// Text next to a fountain: what it is, how to capture it and the progress of each team.
static void RenderMobaFountainHint()
{
    if (g_MobaLevel <= 0 || Hero == NULL)
        return;
    for (int i = 0; i < MOBA_FOUNTAIN_COUNT; ++i)
    {
        const float dx = (float)Hero->PositionX - (float)g_MobaFountains[i][0];
        const float dy = (float)Hero->PositionY - (float)g_MobaFountains[i][1];
        if (dx * dx + dy * dy > 8.f * 8.f)
            continue;

        const MobaFountainInfo& f = g_MobaFountainInfo[i];
        const wchar_t* ownerText = f.owner == 1 ? L"Fuente del equipo azul" : f.owner == 2 ? L"Fuente del equipo rojo" : L"Fuente neutral";
        g_pRenderText->SetFont(g_hFontBold);
        g_pRenderText->SetBgColor(0, 0, 0, 0);
        g_pRenderText->SetTextColor(f.owner == 1 ? 140 : f.owner == 2 ? 255 : 220, f.owner == 1 ? 190 : f.owner == 2 ? 130 : 220, f.owner == 1 ? 255 : f.owner == 2 ? 120 : 220, 255);
        g_pRenderText->RenderText((int)(REFERENCE_WIDTH * 0.5f), 286, ownerText, 0, 0, RT3_SORT_CENTER);

        wchar_t line[96];
        g_pRenderText->SetTextColor(255, 230, 120, 255);
        if (f.owner == g_MyMobaTeam && f.owner != 0)
            mu_swprintf(line, L"Te cura un 10%% de vida por segundo");
        else if (f.contested)
            mu_swprintf(line, L"En disputa: nadie avanza");
        else
            mu_swprintf(line, L"Mant\u00e9n F para capturarla (15 s)");
        g_pRenderText->RenderText((int)(REFERENCE_WIDTH * 0.5f), 300, line, 0, 0, RT3_SORT_CENTER);

        g_pRenderText->SetTextColor(220, 220, 220, 255);
        mu_swprintf(line, L"Azul %d%%   Rojo %d%%", (int)f.bluePct, (int)f.redPct);
        g_pRenderText->RenderText((int)(REFERENCE_WIDTH * 0.5f), 314, line, 0, 0, RT3_SORT_CENTER);
        break;
    }

    // The jungle totems: same capture, 5 s, and they give vision only.
    for (int k = 0; k < MOBA_TOTEM_COUNT; ++k)
    {
        const float dx = (float)Hero->PositionX - (float)g_MobaTotems[k][0];
        const float dy = (float)Hero->PositionY - (float)g_MobaTotems[k][1];
        if (dx * dx + dy * dy > 8.f * 8.f)
            continue;

        static const wchar_t* const colourNames[4] = { L"azul", L"verde", L"rojo", L"amarillo" };
        const MobaFountainInfo& f = g_MobaFountainInfo[MOBA_FOUNTAIN_COUNT + k];
        wchar_t title[64];
        mu_swprintf(title, L"T\u00f3tem %ls (%ls)", colourNames[k], f.owner == 1 ? L"equipo azul" : f.owner == 2 ? L"equipo rojo" : L"neutral");
        g_pRenderText->SetFont(g_hFontBold);
        g_pRenderText->SetBgColor(0, 0, 0, 0);
        g_pRenderText->SetTextColor(f.owner == 1 ? 140 : f.owner == 2 ? 255 : 220, f.owner == 1 ? 190 : f.owner == 2 ? 130 : 220, f.owner == 1 ? 255 : f.owner == 2 ? 120 : 220, 255);
        g_pRenderText->RenderText((int)(REFERENCE_WIDTH * 0.5f), 286, title, 0, 0, RT3_SORT_CENTER);

        wchar_t line[96];
        g_pRenderText->SetTextColor(255, 230, 120, 255);
        if (f.owner == g_MyMobaTeam && f.owner != 0)
            mu_swprintf(line, L"Tu equipo ve alrededor del t\u00f3tem");
        else if (f.contested)
            mu_swprintf(line, L"En disputa: nadie avanza");
        else
            mu_swprintf(line, L"Mant\u00e9n F para capturarlo (5 s): da visi\u00f3n");
        g_pRenderText->RenderText((int)(REFERENCE_WIDTH * 0.5f), 300, line, 0, 0, RT3_SORT_CENTER);
        break;
    }
}

static void RenderMobaChannelBar()
{
    UpdateMobaFountainKey();
    RenderMobaFountainHint();

    if (g_MobaLevel > 0 && g_MobaTeleportTargeting)
    {
        g_pRenderText->SetFont(g_hFontBold);
        g_pRenderText->SetBgColor(0, 0, 0, 0);
        g_pRenderText->SetTextColor(255, 230, 120, 255);
        g_pRenderText->RenderText((int)(REFERENCE_WIDTH * 0.5f), 326, L"Haz clic en un minion aliado (Esc cancela)", 0, 0, RT3_SORT_CENTER);
    }

    if (g_MobaLevel <= 0 || g_MobaChannelKind == 0)
        return;
    if (WorldTime >= g_MobaChannelEnd)
    {
        g_MobaChannelKind = 0;
        return;
    }

    const double total = g_MobaChannelEnd - g_MobaChannelStart;
    const float frac = total > 1.0 ? (float)((WorldTime - g_MobaChannelStart) / total) : 1.f;
    const float w = 220.f, h = 14.f;
    const float x = (REFERENCE_WIDTH - w) * 0.5f;
    const float y = 340.f;

    glColor4f(0.f, 0.f, 0.f, 0.7f);
    RenderColor(x - 2.f, y - 2.f, w + 4.f, h + 4.f);
    if (g_MobaChannelKind == 5)
        glColor4f(1.f, 0.85f, 0.15f, 0.95f);   // fountain capture: yellow like the Castle Siege switch
    else
        glColor4f(0.35f, 0.65f, 1.f, 0.95f);
    RenderColor(x, y, w * frac, h);
    glColor3f(1.f, 1.f, 1.f);
    EndRenderColor();

    g_pRenderText->SetFont(g_hFontBold);
    g_pRenderText->SetBgColor(0, 0, 0, 0);
    g_pRenderText->SetTextColor(255, 255, 255, 255);
    g_pRenderText->RenderText((int)(x + w * 0.5f), (int)(y - 14.f), g_MobaChannelKind == 5 ? L"Capturando la fuente..." : g_MobaChannelKind == 2 ? L"Teletransportando..." : L"Regresando a la base...", 0, 0, RT3_SORT_CENTER);
}

bool SEASON3B::CNewUIMainFrameWindow::Render()
{
    EnableAlphaTest();
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    RenderFrame();

    m_pNewUI3DRenderMng->RenderUI2DEffect(ITEMHOTKEYNUMBER_CAMERA_Z_ORDER, UI2DEffectCallback, this, 0, 0);

    g_pSkillList->RenderCurrentSkillAndHotSkillList();

    EnableAlphaTest();
    RenderLifeMana();
    RenderGuageSD();
    RenderGuageAG();
    RenderButtons();
    RenderExperience();
    RenderMobaScoreboard();
    RenderMobaChannelBar();
    DisableAlphaBlend();

    // The always-on corner minimap for the MOBA arena used to be drawn here, but
    // this HUD frame has one of the highest layer depths (10.6), so it covered
    // every window the player opened. It is now drawn by CNewUIManager::Render at
    // a low z instead (see RenderCornerOverlayIfActive).

    return true;
}

void SEASON3B::CNewUIMainFrameWindow::Render3D()
{
    m_ItemHotKey.RenderItems();
}

void SEASON3B::CNewUIMainFrameWindow::UI2DEffectCallback(LPVOID pClass, DWORD dwParamA, DWORD dwParamB)
{
    g_pMainFrame->RenderHotKeyItemCount();
}

bool SEASON3B::CNewUIMainFrameWindow::IsVisible() const
{
    return CNewUIObj::IsVisible();
}

void SEASON3B::CNewUIMainFrameWindow::RenderFrame()
{
    if (g_MobaLevel > 0)
    {
        return;   // in a MOBA match the vanilla bar art is not drawn: the game shows through and the slots bring their own frames
    }

    float width, height;
    float x, y;

    width = 256.f; height = 51.f;
    x = 0.f; y = (float)REFERENCE_HEIGHT - height;
    SEASON3B::RenderImage(IMAGE_MENU_1, x, y, width, height);
    width = 128.f;
    x = 256.f;
    SEASON3B::RenderImage(IMAGE_MENU_2, x, y, width, height);
    width = 256.f;
    x = 256.f + 128.f;
    SEASON3B::RenderImage(IMAGE_MENU_3, x, y, width, height);

    if (g_pSkillList->IsSkillListUp() == true)
    {
        width = 160.f; height = 40.f;
        x = 222.f;
        SEASON3B::RenderImage(IMAGE_MENU_2_1, x, y, width, height);
    }
}

void SEASON3B::CNewUIMainFrameWindow::RenderLifeMana()
{
    DWORD wLifeMax, wLife, wManaMax, wMana;

    if (gCharacterManager.IsMasterLevel(Hero->Class) == true)
    {
        wLifeMax = Master_Level_Data.wMaxLife;
        wLife = std::min<int>(std::max<int>(0, CharacterAttribute->Life), wLifeMax);
        wManaMax = Master_Level_Data.wMaxMana;
        wMana = std::min<int>(std::max<int>(0, CharacterAttribute->Mana), wManaMax);
    }
    else
    {
        wLifeMax = CharacterAttribute->LifeMax;
        wLife = std::min<int>(std::max<int>(0, CharacterAttribute->Life), wLifeMax);
        wManaMax = CharacterAttribute->ManaMax;
        wMana = std::min<int>(std::max<int>(0, CharacterAttribute->Mana), wManaMax);
    }

    if (wLifeMax > 0)
    {
        if (wLife > 0 && (wLife / (float)wLifeMax) < 0.2f)
        {
            PlayBuffer(SOUND_HEART);
        }
    }

    float fLife = 0.f;
    float fMana = 0.f;

    if (wLifeMax > 0)
    {
        fLife = (wLifeMax - wLife) / (float)wLifeMax;
    }
    if (wManaMax > 0)
    {
        fMana = (wManaMax - wMana) / (float)wManaMax;
    }

    float width, height;
    float x, y;
    float fY, fH, fV;

    // life
    width = 45.f;
    x = 158;
    height = 39.f;
    y = (float)REFERENCE_HEIGHT - 48.f;

    wchar_t strTipText[256];
    if (g_MobaLevel <= 0)   // in a MOBA match the life is a bar of the action bar (MobaBarSlots::RenderVitalBars)
    {
        fY = y + (fLife * height);
        fH = height - (fLife * height);
        fV = fLife;
        if (g_isCharacterBuff((&Hero->Object), eDeBuff_Poison))
        {
            RenderBitmap(IMAGE_GAUGE_GREEN, x, fY, width, fH, 0.f, fV * height / 64.f, width / 64.f, (1.0f - fV) * height / 64.f);
        }
        else
        {
            RenderBitmap(IMAGE_GAUGE_RED, x, fY, width, fH, 0.f, fV * height / 64.f, width / 64.f, (1.0f - fV) * height / 64.f);
        }

        SEASON3B::RenderNumber(x + 25, REFERENCE_HEIGHT - 18, wLife);

        if (SEASON3B::CheckMouseIn(x, y, width, height) == true)
        {
            mu_swprintf(strTipText, I18N::Game::LifeDD, wLife, wLifeMax);
            RenderTipText((int)x, (int)418, strTipText);
        }
    }

    if (g_MobaLevel > 0)
    {
        return;   // in a MOBA match the mana is a bar of the action bar (MobaBarSlots::RenderResourceBars)
    }

    // mana
    width = 45.f;
    x = 256.f + 128.f + 53.f;
    height = 39.f;
    y = (float)REFERENCE_HEIGHT - 48.f;

    fY = y + (fMana * height);
    fH = height - (fMana * height);
    fV = fMana;
    RenderBitmap(IMAGE_GAUGE_BLUE, x, fY, width, fH, 0.f, fV * height / 64.f, width / 64.f, (1.0f - fV) * height / 64.f);

    SEASON3B::RenderNumber(x + 30, REFERENCE_HEIGHT - 18, wMana);

    // mana
    if (SEASON3B::CheckMouseIn(x, y, width, height) == true)
    {
        mu_swprintf(strTipText, I18N::Game::ManaDD359, wMana, wManaMax);
        RenderTipText((int)x, (int)418, strTipText);
    }
}

void SEASON3B::CNewUIMainFrameWindow::RenderGuageAG()
{
    if (g_MobaLevel > 0)
    {
        return;   // in a MOBA match the AG is a bar of the action bar (MobaBarSlots::RenderResourceBars)
    }

    float x, y, width, height;
    float fY, fH, fV;

    DWORD dwMaxSkillMana, dwSkillMana;

    if (gCharacterManager.IsMasterLevel(Hero->Class) == true)
    {
        dwMaxSkillMana = std::max<int>(1, Master_Level_Data.wMaxBP);
        dwSkillMana = std::min<int>(dwMaxSkillMana, CharacterAttribute->SkillMana);
    }
    else
    {
        dwMaxSkillMana = std::max<int>(1, CharacterAttribute->SkillManaMax);
        dwSkillMana = std::min<int>(dwMaxSkillMana, CharacterAttribute->SkillMana);
    }

    float fSkillMana = 0.0f;

    if (dwMaxSkillMana > 0)
    {
        fSkillMana = (dwMaxSkillMana - dwSkillMana) / (float)dwMaxSkillMana;
    }

    width = 16.f, height = 39.f;
    x = 256 + 128 + 36; y = (float)REFERENCE_HEIGHT - 49.f;
    fY = y + (fSkillMana * height);
    fH = height - (fSkillMana * height);
    fV = fSkillMana;

    RenderBitmap(IMAGE_GAUGE_AG, x, fY, width, fH, 0.f, fV * height / 64.f, width / 16.f, (1.0f - fV) * height / 64.f);
    SEASON3B::RenderNumber(x + 10, REFERENCE_HEIGHT - 18, (int)dwSkillMana);

    if (SEASON3B::CheckMouseIn(x, y, width, height) == true)
    {
        wchar_t strTipText[256];

        mu_swprintf(strTipText, I18N::Game::AGDD, dwSkillMana, dwMaxSkillMana);
        RenderTipText((int)x - 20, (int)418, strTipText);
    }
}

void SEASON3B::CNewUIMainFrameWindow::RenderGuageSD()
{
    if (g_MobaLevel > 0)
    {
        return;   // in a MOBA match the shield is a bar of the action bar (MobaBarSlots::RenderVitalBars)
    }

    float x, y, width, height;
    float fY, fH, fV;
    DWORD wMaxShield, wShield;

    //Master_Level_Data.wMaxShield
    if (gCharacterManager.IsMasterLevel(Hero->Class) == true)
    {
        wMaxShield = std::max<int>(1, Master_Level_Data.wMaxShield);
        wShield = std::min<int>(wMaxShield, CharacterAttribute->Shield);
    }
    else
    {
        wMaxShield = std::max<int>(1, CharacterAttribute->ShieldMax);
        wShield = std::min<int>(wMaxShield, CharacterAttribute->Shield);
    }

    float fShield = 0.0f;

    if (wMaxShield > 0)
    {
        fShield = (wMaxShield - wShield) / (float)wMaxShield;
    }

    width = 16.f, height = 39.f;
    x = 204; y = (float)REFERENCE_HEIGHT - 49.f;
    fY = y + (fShield * height);
    fH = height - (fShield * height);
    fV = fShield;

    RenderBitmap(IMAGE_GAUGE_SD, x, fY, width, fH, 0.f, fV * height / 64.f, width / 16.f, (1.0f - fV) * height / 64.f);
    SEASON3B::RenderNumber(x + 15, REFERENCE_HEIGHT - 18, (int)wShield);

    height = 39.f;
    y = (float)REFERENCE_HEIGHT - 10.f - 39.f;
    if (SEASON3B::CheckMouseIn(x, y, width, height) == true)
    {
        wchar_t strTipText[256];

        mu_swprintf(strTipText, I18N::Game::SDDD, wShield, wMaxShield);
        RenderTipText((int)x - 20, (int)418, strTipText);
    }
}

void SEASON3B::CNewUIMainFrameWindow::RenderExperience()
{
    __int64 wLevel;
    __int64 dwNexExperience;
    __int64 dwExperience;
    double x, y, width, height;
    const auto buildExpSegment = [](const double ratio, int& digit, double& fraction)
    {
        const double clampedRatio = std::clamp(ratio, 0.0, 1.0);
        if (clampedRatio >= 1.0)
        {
            digit = 9;
            fraction = 1.0;
            return;
        }

        const double scaled = clampedRatio * 10.0;
        digit = std::clamp(static_cast<int>(scaled), 0, 9);
        fraction = scaled - static_cast<double>(static_cast<long long>(scaled));
        fraction = std::clamp(fraction, 0.0, 1.0);
    };

    // Custom MOBA game mode: the bar tracks the champion level (1..30), not MU exp.
    const bool bMoba = (g_MobaLevel > 0);
    const bool bUseMaster = !bMoba
        && gCharacterManager.IsMasterExperienceActive(CharacterAttribute->Class, CharacterAttribute->Level) == true;

    if (bMoba)
    {
        wLevel = (__int64)g_MobaLevel;
        dwExperience = (__int64)g_MobaExp;
        dwNexExperience = (__int64)((g_MobaNextExp > 0) ? g_MobaNextExp : (g_MobaExp > 0 ? g_MobaExp : 1));
    }
    else if (bUseMaster)
    {
        wLevel = (__int64)Master_Level_Data.nMLevel;
        dwNexExperience = (__int64)Master_Level_Data.lNext_MasterLevel_Experince;
        dwExperience = (__int64)Master_Level_Data.lMasterLevel_Experince;
    }
    else
    {
        wLevel = CharacterAttribute->Level;
        dwNexExperience = CharacterAttribute->NextExperience;
        dwExperience = CharacterAttribute->Experience;
    }

    if (bUseMaster)
    {
        x = 0; y = 470; width = 6; height = 4;

        __int64 iTotalLevel = wLevel + 400;
        __int64 iTOverLevel = iTotalLevel - 255;
        __int64 iBaseExperience = 0;

        __int64 iData_Master =	// A
            (
                (
                    (__int64)9 + (__int64)iTotalLevel
                    )
                * (__int64)iTotalLevel
                * (__int64)iTotalLevel
                * (__int64)10
                )
            +
            (
                (
                    (__int64)9 + (__int64)iTOverLevel
                    )
                * (__int64)iTOverLevel
                * (__int64)iTOverLevel
                * (__int64)1000
                );
        iBaseExperience = (iData_Master - (__int64)3892250000) / (__int64)2;	// B

        const __int64 lowerBound = iBaseExperience;
        __int64 upperBound = dwNexExperience;
        if (upperBound < lowerBound)
        {
            upperBound = lowerBound;
        }

        const double fNeedExp = static_cast<double>(upperBound - lowerBound);
        const double fClampedExp = std::clamp(static_cast<double>(dwExperience), static_cast<double>(lowerBound), static_cast<double>(upperBound));
        const double fRatio = (fNeedExp > 0.0) ? std::clamp((fClampedExp - static_cast<double>(lowerBound)) / fNeedExp, 0.0, 1.0) : 0.0;
        int iExp = 0;
        double fProgress = 0.0;
        buildExpSegment(fRatio, iExp, fProgress);

        if (m_bExpEffect == true)
        {
            double fPreProgress = 0.f;
            if (m_loPreExp < lowerBound)
            {
                x = 2.f; y = 473.f; width = fProgress * 629.f; height = 4.f;
                RenderBitmap(IMAGE_MASTER_GAUGE_BAR, x, y, width, height, 0.f, 0.f, 6.f / 8.f, 4.f / 4.f);
                glColor4f(1.f, 1.f, 1.f, 0.6f);
                RenderColor(x, y, width, height);
                EndRenderColor();
            }
            else
            {
                int iPreExpBarNum = 0;
                if (fNeedExp > 0.f)
                {
                    const double fPreClampedExp = std::clamp(static_cast<double>(m_loPreExp), static_cast<double>(lowerBound), static_cast<double>(upperBound));
                    const double fPreRatio = std::clamp((fPreClampedExp - static_cast<double>(lowerBound)) / fNeedExp, 0.0, 1.0);
                    buildExpSegment(fPreRatio, iPreExpBarNum, fPreProgress);
                }

                if (iExp > iPreExpBarNum)
                {
                    x = 2.f; y = 473.f; width = fProgress * 629.f; height = 4.f;
                    RenderBitmap(IMAGE_MASTER_GAUGE_BAR, x, y, width, height, 0.f, 0.f, 6.f / 8.f, 4.f / 4.f);
                    glColor4f(1.f, 1.f, 1.f, 0.6f);
                    RenderColor(x, y, width, height);
                    EndRenderColor();
                }
                else
                {
                    double fGapProgress = fProgress - fPreProgress;
                    fGapProgress = std::clamp(fGapProgress, 0.0, 1.0);
                    x = 2.f; y = 473.f; width = (double)fPreProgress * (double)629.f; height = 4.f;
                    RenderBitmap(IMAGE_MASTER_GAUGE_BAR, x, y, width, height, 0.f, 0.f, 6.f / 8.f, 4.f / 4.f);

                    x += width; width = (double)fGapProgress * (double)629.f;
                    RenderBitmap(IMAGE_MASTER_GAUGE_BAR, x, y, width, height, 0.f, 0.f, 6.f / 8.f, 4.f / 4.f);
                    glColor4f(1.f, 1.f, 1.f, 0.6f);
                    RenderColor(x, y, width, height);
                    EndRenderColor();
                }
            }
        }
        else
        {
            x = 2.f; y = 473.f; width = fProgress * 629.f; height = 4.f;
            RenderBitmap(IMAGE_MASTER_GAUGE_BAR, x, y, width, height, 0.f, 0.f, 6.f / 8.f, 4.f / 4.f);
        }

        x = 635.f; y = 469.f;
        SEASON3B::RenderNumber(x, y, iExp);

        if (bMoba)
        {
            // Champion level, always visible (the native level number belongs to the real, level-400 character).
            wchar_t strMobaLevel[32];
            mu_swprintf(strMobaLevel, L"Nv %d", g_MobaLevel);
            g_pRenderText->SetFont(g_hFontBold);
            g_pRenderText->SetBgColor(0, 0, 0, 160);
            g_pRenderText->SetTextColor(255, 225, 150, 255);
            g_pRenderText->RenderText(2, 460, strMobaLevel, 0, 0, RT3_SORT_LEFT);
            g_pRenderText->SetBgColor(0, 0, 0, 0);
        }

        x = 2.f; y = 473.f; width = 629.f; height = 4.f;
        if (SEASON3B::CheckMouseIn(x, y, width, height) == true)
        {
            wchar_t strTipText[256];

            mu_swprintf(strTipText, I18N::Game::EXPI64dI64d, dwExperience, dwNexExperience);
            RenderTipText(280, 418, strTipText);
        }
    }
    else
    {
        x = 0; y = 470; width = 6; height = 4;

        __int64 iPriorLevel = wLevel - 1;
        __int64 iPriorExperience = 0;

        // MOBA: g_MobaExp is already relative to the current champion level, so the
        // level starts at 0 experience (no MU per-level formula).
        if (!bMoba && iPriorLevel > 0)
        {
            iPriorExperience = static_cast<__int64>(GetExperienceOfNextLevel(static_cast<int>(iPriorLevel)));
        }

        const __int64 lowerBound = iPriorExperience;
        __int64 upperBound = dwNexExperience;
        if (upperBound < lowerBound)
        {
            upperBound = lowerBound;
        }

        const double fNeedExp = static_cast<double>(upperBound - lowerBound);
        const double fClampedExp = std::clamp(static_cast<double>(dwExperience), static_cast<double>(lowerBound), static_cast<double>(upperBound));
        const double fRatio = (fNeedExp > 0.0) ? std::clamp((fClampedExp - static_cast<double>(lowerBound)) / fNeedExp, 0.0, 1.0) : 0.0;
        int iExp = 0;
        double fProgress = 0.0;
        buildExpSegment(fRatio, iExp, fProgress);

        if (m_bExpEffect == true)
        {
            double fPreProgress = 0.f;
            if (m_dwPreExp < lowerBound)
            {
                x = 2.f; y = 473.f; width = fProgress * 629.f; height = 4.f;
                RenderBitmap(IMAGE_GAUGE_EXBAR, x, y, width, height, 0.f, 0.f, 6.f / 8.f, 4.f / 4.f);
                glColor4f(1.f, 1.f, 1.f, 0.4f);
                RenderColor(x, y, width, height);
                EndRenderColor();
            }
            else
            {
                int iPreExpBarNum = 0;
                if (fNeedExp > 0.f)
                {
                    const double fPreClampedExp = std::clamp(static_cast<double>(m_dwPreExp), static_cast<double>(lowerBound), static_cast<double>(upperBound));
                    const double fPreRatio = std::clamp((fPreClampedExp - static_cast<double>(lowerBound)) / fNeedExp, 0.0, 1.0);
                    buildExpSegment(fPreRatio, iPreExpBarNum, fPreProgress);
                }

                if (iExp > iPreExpBarNum)
                {
                    x = 2.f; y = 473.f; width = fProgress * 629.f; height = 4.f;
                    RenderBitmap(IMAGE_GAUGE_EXBAR, x, y, width, height, 0.f, 0.f, 6.f / 8.f, 4.f / 4.f);
                    glColor4f(1.f, 1.f, 1.f, 0.4f);
                    RenderColor(x, y, width, height);
                    EndRenderColor();
                }
                else
                {
                    double fGapProgress = fProgress - fPreProgress;
                    fGapProgress = std::clamp(fGapProgress, 0.0, 1.0);
                    x = 2.f; y = 473.f; width = fPreProgress * 629.f; height = 4.f;
                    RenderBitmap(IMAGE_GAUGE_EXBAR, x, y, width, height, 0.f, 0.f, 6.f / 8.f, 4.f / 4.f);
                    x += width; width = fGapProgress * 629.f;
                    RenderBitmap(IMAGE_GAUGE_EXBAR, x, y, width, height, 0.f, 0.f, 6.f / 8.f, 4.f / 4.f);
                    glColor4f(1.f, 1.f, 1.f, 0.4f);
                    RenderColor(x, y, width, height);
                    EndRenderColor();
                }
            }
        }
        else
        {
            x = 2.f; y = 473.f; width = fProgress * 629.f; height = 4.f;
            RenderBitmap(IMAGE_GAUGE_EXBAR, x, y, width, height, 0.f, 0.f, 6.f / 8.f, 4.f / 4.f);
        }

        x = 635.f; y = 469.f;
        SEASON3B::RenderNumber(x, y, iExp);

        x = 2.f; y = 473.f; width = 629.f; height = 4.f;
        if (SEASON3B::CheckMouseIn(x, y, width, height) == true)
        {
            wchar_t strTipText[256];

            mu_swprintf(strTipText, I18N::Game::EXPI64dI64d, dwExperience, dwNexExperience);
            RenderTipText(280, 418, strTipText);
        }
    }
}

void SEASON3B::CNewUIMainFrameWindow::RenderHotKeyItemCount()
{
    m_ItemHotKey.RenderItemCount();
}

void SEASON3B::CNewUIMainFrameWindow::RenderButtons()
{
    // Custom MOBA game mode: the right-side command boxes are replaced by skill slots
    // 6-9; their functions are on keys (C = character, inventory key, ESC = menu).
    if (g_MobaLevel > 0)
    {
        return;
    }

#ifdef PBG_ADD_INGAMESHOP_UI_MAINFRAME
    m_BtnCShop.Render();
#endif //defined PBG_ADD_INGAMESHOP_UI_MAINFRAME

    RenderCharInfoButton();
    m_BtnMyInven.Render();

    RenderFriendButton();

    m_BtnWindow.Render();
}

void SEASON3B::CNewUIMainFrameWindow::RenderCharInfoButton()
{
    m_BtnChaInfo.Render();

    if (g_QuestMng.IsQuestIndexByEtcListEmpty())
        return;

    if (g_Time.GetTimeCheck(5, 500))
        m_bButtonBlink = !m_bButtonBlink;

    if (m_bButtonBlink)
    {
        if (!(g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_QUEST_PROGRESS_ETC)
            || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_CHARACTER)))
            RenderImage(IMAGE_MENU_BTN_CHAINFO, 489 + 30, REFERENCE_HEIGHT - 51, 30, 41, 0.0f, 41.f);
    }
}

void SEASON3B::CNewUIMainFrameWindow::RenderFriendButton()
{
    m_BtnFriend.Render();

    int iBlinkTemp = g_pFriendMenu->GetBlinkTemp();
    BOOL bIsAlertTime = (iBlinkTemp % 24 < 12);

    if (g_pFriendMenu->IsNewChatAlert() && bIsAlertTime)
    {
        RenderFriendButtonState();
    }
    if (g_pFriendMenu->IsNewMailAlert())
    {
        if (bIsAlertTime)
        {
            RenderFriendButtonState();

            if (iBlinkTemp % 24 == 11)
            {
                g_pFriendMenu->IncreaseLetterBlink();
            }
        }
    }
    else if (g_pLetterList->CheckNoReadLetter())
    {
        RenderFriendButtonState();
    }

    g_pFriendMenu->IncreaseBlinkTemp();
}

void SEASON3B::CNewUIMainFrameWindow::RenderFriendButtonState()
{
#ifdef PBG_ADD_INGAMESHOP_UI_MAINFRAME
    if (g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_FRIEND) == true)
    {
        RenderImage(IMAGE_MENU_BTN_FRIEND, 489 + (30 * 3), REFERENCE_HEIGHT - 51, 30, 41, 0.0f, 123.f);
    }
    else
    {
        RenderImage(IMAGE_MENU_BTN_FRIEND, 489 + (30 * 3), REFERENCE_HEIGHT - 51, 30, 41, 0.0f, 41.f);
    }
#else //defined PBG_ADD_INGAMESHOP_UI_MAINFRAME
    if (g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_FRIEND) == true)
    {
        RenderImage(IMAGE_MENU_BTN_FRIEND, 488 + 76, REFERENCE_HEIGHT - 51, 38, 42, 0.0f, 126.f);
    }
    else
    {
        RenderImage(IMAGE_MENU_BTN_FRIEND, 488 + 76, REFERENCE_HEIGHT - 51, 38, 42, 0.0f, 42.f);
    }
#endif//defined PBG_ADD_INGAMESHOP_UI_MAINFRAME
}

bool SEASON3B::CNewUIMainFrameWindow::UpdateMouseEvent()
{
    if (g_pNewUIHotKey->IsStateGameOver() == true)
    {
        return true;
    }

    if (m_ItemHotKey.UpdateMouseEvent() == false)
    {
        return false;
    }

    if (BtnProcess() == true)
    {
        return false;
    }

    return true;
}

bool SEASON3B::CNewUIMainFrameWindow::BtnProcess()
{
    // Custom MOBA game mode: the right-side command boxes (Inventory / Character /
    // Shop / Friend / Menu) are not rendered and their hit rectangles overlap the
    // relocated skill slots 9-11, so ignore them entirely here.
    if (g_MobaLevel > 0)
    {
        return false;
    }

    if (g_pNewUIHotKey->CanUpdateKeyEventRelatedMyInventory() == true)
    {
        if (m_BtnMyInven.UpdateMouseEvent() == true)
        {
            g_pNewUISystem->Toggle(SEASON3B::INTERFACE_INVENTORY);
            PlayBuffer(SOUND_CLICK01);
            return true;
        }
    }
    else if (g_pNewUIHotKey->CanUpdateKeyEvent() == true)
    {
        if (m_BtnMyInven.UpdateMouseEvent() == true)
        {
            g_pNewUISystem->Toggle(SEASON3B::INTERFACE_INVENTORY);
            PlayBuffer(SOUND_CLICK01);
            return true;
        }
        else if (m_BtnChaInfo.UpdateMouseEvent() == true)
        {
            g_pNewUISystem->Toggle(SEASON3B::INTERFACE_CHARACTER);

            PlayBuffer(SOUND_CLICK01);

            if (g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_CHARACTER))
                g_QuestMng.SendQuestIndexByEtcSelection();

            return true;
        }
        else if (m_BtnFriend.UpdateMouseEvent() == true)
        {
            if (gMapManager.InChaosCastle() == true)
            {
                PlayBuffer(SOUND_CLICK01);
                return true;
            }

            int iLevel = CharacterAttribute->Level;

            if (iLevel < 6)
            {
                if (g_pSystemLogBox->CheckChatRedundancy(I18N::Game::YouMustBeAtLeastLevel6ToUseTheMyFriendFunction) == FALSE)
                {
                    g_pSystemLogBox->AddText(I18N::Game::YouMustBeAtLeastLevel6ToUseTheMyFriendFunction, SEASON3B::TYPE_SYSTEM_MESSAGE);
                }
            }
            else
            {
                g_pNewUISystem->Toggle(SEASON3B::INTERFACE_FRIEND);
            }
            PlayBuffer(SOUND_CLICK01);
            return true;
        }
        else if (m_BtnWindow.UpdateMouseEvent() == true)
        {
            g_pNewUISystem->Toggle(SEASON3B::INTERFACE_WINDOW_MENU);
            PlayBuffer(SOUND_CLICK01);
            return true;
        }

#ifdef PBG_ADD_INGAMESHOP_UI_MAINFRAME
        else if (m_BtnCShop.UpdateMouseEvent() == true)
        {
            if (g_pInGameShop->IsInGameShopOpen() == false)
                return false;

#ifdef KJH_MOD_SHOP_SCRIPT_DOWNLOAD
            if (g_InGameShopSystem->IsScriptDownload() == true)
            {
                if (g_InGameShopSystem->ScriptDownload() == false)
                    return false;
            }

            if (g_InGameShopSystem->IsBannerDownload() == true)
            {
                g_InGameShopSystem->BannerDownload();
            }
#endif // KJH_MOD_SHOP_SCRIPT_DOWNLOAD

            if (g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_INGAMESHOP) == false)
            {
                if (g_InGameShopSystem->GetIsRequestShopOpenning() == false)
                {
                    SocketClient->ToGameServer()->SendCashShopOpenState(0);
                    g_InGameShopSystem->SetIsRequestShopOpenning(true);

#ifdef KJH_MOD_SHOP_SCRIPT_DOWNLOAD
                    g_pMainFrame->SetBtnState(MAINFRAME_BTN_PARTCHARGE, true);
#endif // KJH_MOD_SHOP_SCRIPT_DOWNLOAD
                }
            }
            else
            {
                SocketClient->ToGameServer()->SendCashShopOpenState(1);
                g_pNewUISystem->Hide(SEASON3B::INTERFACE_INGAMESHOP);
            }

            return true;
        }
#endif //PBG_ADD_INGAMESHOP_UI_MAINFRAME
    }

    return false;
}

bool SEASON3B::CNewUIMainFrameWindow::UpdateKeyEvent()
{
    if (m_ItemHotKey.UpdateKeyEvent() == false)
    {
        return false;
    }
    return true;
}

bool SEASON3B::CNewUIMainFrameWindow::Update()
{
    if (m_bExpEffect == true)
    {
        if (timeGetTime() - m_dwExpEffectTime > 2000)
        {
            m_bExpEffect = false;
            m_dwExpEffectTime = 0;
            m_dwGetExp = 0;
        }
    }

    return true;
}

float SEASON3B::CNewUIMainFrameWindow::GetLayerDepth()
{
    return 10.6f;
}

float SEASON3B::CNewUIMainFrameWindow::GetKeyEventOrder()
{
    return 2.9f;
}

void SEASON3B::CNewUIMainFrameWindow::SetItemHotKey(int iHotKey, int iItemType, int iItemLevel)
{
    m_ItemHotKey.SetHotKey(iHotKey, iItemType, iItemLevel);
}

int SEASON3B::CNewUIMainFrameWindow::GetItemHotKey(int iHotKey)
{
    return m_ItemHotKey.GetHotKey(iHotKey);
}

int SEASON3B::CNewUIMainFrameWindow::GetItemHotKeyLevel(int iHotKey)
{
    return m_ItemHotKey.GetHotKeyLevel(iHotKey);
}

void SEASON3B::CNewUIMainFrameWindow::UseHotKeyItemRButton()
{
    m_ItemHotKey.UseItemRButton();
}

void SEASON3B::CNewUIMainFrameWindow::UpdateItemHotKey()
{
    m_ItemHotKey.UpdateKeyEvent();
}

void SEASON3B::CNewUIMainFrameWindow::ResetSkillHotKey()
{
    g_pSkillList->Reset();
}

void SEASON3B::CNewUIMainFrameWindow::SetSkillHotKey(int iHotKey, int iSkillType)
{
    g_pSkillList->SetHotKey(iHotKey, iSkillType);
}

int SEASON3B::CNewUIMainFrameWindow::GetSkillHotKey(int iHotKey)
{
    return g_pSkillList->GetHotKey(iHotKey);
}

int SEASON3B::CNewUIMainFrameWindow::GetSkillHotKeyIndex(int iSkillType)
{
    return g_pSkillList->GetSkillIndex(iSkillType);
}

SEASON3B::CNewUIItemHotKey::CNewUIItemHotKey()
{
    for (int i = 0; i < HOTKEY_COUNT; ++i)
    {
        m_iHotKeyItemType[i] = -1;
        m_iHotKeyItemLevel[i] = 0;
    }
}

SEASON3B::CNewUIItemHotKey::~CNewUIItemHotKey()
{
}

namespace
{
    // Auto potion outside the MOBA: N turns it on and off, Shift+N changes the share of life at which it drinks.
    constexpr int AUTO_POTION_THRESHOLDS[] = { 70, 90, 50 };
    constexpr int AUTO_POTION_MANA_PERCENT = 30;
    constexpr DWORD AUTO_POTION_INTERVAL_MS = 1000;   // the server allows one potion per second

    bool s_autoPotion = false;
    int s_autoPotionThreshold = 0;
    DWORD s_autoPotionLast = 0;

    void SayAutoPotion()
    {
        wchar_t text[96] = {};
        if (s_autoPotion)
        {
            swprintf_s(text, L"Auto-pocion encendida: bebe con la vida bajo %d%%.", AUTO_POTION_THRESHOLDS[s_autoPotionThreshold]);
        }
        else
        {
            wcscpy_s(text, L"Auto-pocion apagada.");
        }

        g_pSystemLogBox->AddText(text, SEASON3B::TYPE_SYSTEM_MESSAGE);
    }

    bool IsBelowPercent(int current, int maximum, int percent)
    {
        return maximum > 0 && current > 0 && current * 100LL < (long long)maximum * percent;
    }

    void DrinkAutoPotion()
    {
        if (!s_autoPotion || g_MobaLevel > 0 || Hero == nullptr || CharacterAttribute == nullptr)
            return;

        const DWORD now = timeGetTime();
        if (now - s_autoPotionLast < AUTO_POTION_INTERVAL_MS)
            return;

        const bool master = gCharacterManager.IsMasterLevel(Hero->Class) == true;
        const int lifeMax = master ? (int)Master_Level_Data.wMaxLife : (int)CharacterAttribute->LifeMax;
        const int shieldMax = master ? (int)Master_Level_Data.wMaxShield : (int)CharacterAttribute->ShieldMax;
        const int manaMax = master ? (int)Master_Level_Data.wMaxMana : (int)CharacterAttribute->ManaMax;
        const int threshold = AUTO_POTION_THRESHOLDS[s_autoPotionThreshold];

        int index = -1;
        if (IsBelowPercent((int)CharacterAttribute->Life, lifeMax, threshold)
            || IsBelowPercent((int)CharacterAttribute->Shield, shieldMax, threshold))
        {
            index = g_pMyInventory->FindItemReverseIndex((short)ITEM_LARGE_COMPLEX_POTION);
        }

        if (index == -1 && IsBelowPercent((int)CharacterAttribute->Mana, manaMax, AUTO_POTION_MANA_PERCENT))
        {
            index = g_pMyInventory->FindItemReverseIndex((short)ITEM_LARGE_MANA_POTION);
        }

        if (index != -1)
        {
            SendRequestUse(index, 0);
            s_autoPotionLast = now;
        }
    }
}

bool SEASON3B::CNewUIItemHotKey::UpdateKeyEvent()
{
    if (g_MobaLevel > 0)
    {
        return true;   // the MOBA potions live in the action bar (MobaBarSlots)
    }

    if (SEASON3B::IsPress('N') == true)
    {
        if (SEASON3B::IsRepeat(VK_SHIFT) == true)
        {
            s_autoPotionThreshold = (s_autoPotionThreshold + 1) % (int)(std::size(AUTO_POTION_THRESHOLDS));
            s_autoPotion = true;
        }
        else
        {
            s_autoPotion = !s_autoPotion;
        }

        SayAutoPotion();
        return false;
    }

    int iIndex = -1;

    if (SEASON3B::IsPress('Q') == true)
    {
        iIndex = GetHotKeyItemIndex(HOTKEY_Q);
    }
    else if (SEASON3B::IsPress('W') == true)
    {
        iIndex = GetHotKeyItemIndex(HOTKEY_W);
    }
    else if (SEASON3B::IsPress('E') == true)
    {
        iIndex = GetHotKeyItemIndex(HOTKEY_E);
    }
    else if (SEASON3B::IsPress('R') == true)
    {
        iIndex = GetHotKeyItemIndex(HOTKEY_R);
    }

    if (iIndex != -1)
    {
        ITEM* pItem = NULL;
        pItem = g_pMyInventory->FindItem(iIndex);
        if ((pItem->Type >= ITEM_POTION + 78 && pItem->Type <= ITEM_POTION + 82))
        {
            std::list<eBuffState> secretPotionbufflist;
            secretPotionbufflist.push_back(eBuff_SecretPotion1);
            secretPotionbufflist.push_back(eBuff_SecretPotion2);
            secretPotionbufflist.push_back(eBuff_SecretPotion3);
            secretPotionbufflist.push_back(eBuff_SecretPotion4);
            secretPotionbufflist.push_back(eBuff_SecretPotion5);

            if (g_isCharacterBufflist((&Hero->Object), secretPotionbufflist) != eBuffNone) {
                SEASON3B::CreateOkMessageBox(I18N::Game::YouCannotUseThisItemWhileThePotionEffectsRemainActive, RGBA(255, 30, 0, 255));
            }
            else {
                SendRequestUse(iIndex, 0);
            }
        }
        else

        {
            SendRequestUse(iIndex, 0);
        }
        return false;
    }

    return true;
}

bool SEASON3B::CNewUIItemHotKey::UpdateMouseEvent()
{
    if (g_MobaLevel > 0)
    {
        return true;   // the MOBA bar takes the dropped items itself
    }

    // Only meaningful while an item is being dragged on the cursor.
    SEASON3B::CNewUIPickedItem* pPicked = g_pPickedItem;
    if (pPicked == NULL)
    {
        return true;
    }

    ITEM* pItem = pPicked->GetItem();
    if (pItem == NULL)
    {
        return true;
    }

    if (!MouseLButtonPush)
    {
        return true;
    }

    for (int i = 0; i < HOTKEY_COUNT; ++i)
    {
        const int x = 10 + (i * 38);
        const int y = 443;
        if (SEASON3B::CheckMouseIn(x, y, 20, 20) == false)
        {
            continue;
        }

        MouseLButtonPush = false;

        if (CNewUIMyInventory::CanRegisterItemHotKey(pItem->Type) == true)
        {
            SetHotKey(i, pItem->Type, pItem->Level);
            PlayBuffer(SOUND_CLICK01);
        }

        // The item was only read, never moved: return it to its source slot.
        SEASON3B::CNewUIInventoryCtrl::BackupPickedItem();
        return false;
    }

    return true;
}

int SEASON3B::CNewUIItemHotKey::GetHotKeyItemIndex(int iType, bool bItemCount)
{
    int iStartItemType = 0, iEndItemType = 0;
    int i, j;

    // Custom MOBA game mode: the Q/W/E/R slots are dedicated consumable slots that
    // start empty. Skip the vanilla "show the first healing/mana/shield item in the
    // bag" fallback so an unassigned slot stays blank until the player binds one.
    if (g_MobaLevel > 0 && iType >= 0 && iType < HOTKEY_COUNT && m_iHotKeyItemType[iType] == -1)
    {
        return bItemCount ? 0 : -1;
    }

    switch (iType)
    {
    case HOTKEY_Q:
        if (GetHotKeyCommonItem(iType, iStartItemType, iEndItemType) == false)
        {
            if (m_iHotKeyItemType[iType] >= ITEM_SMALL_MANA_POTION && m_iHotKeyItemType[iType] <= ITEM_LARGE_MANA_POTION)
            {
                iStartItemType = ITEM_LARGE_MANA_POTION; iEndItemType = ITEM_SMALL_MANA_POTION;
            }
            else if (g_pMyInventory->FindItemReverseIndex((short)ITEM_LARGE_COMPLEX_POTION) != -1)
            {
                iStartItemType = ITEM_LARGE_COMPLEX_POTION; iEndItemType = ITEM_SMALL_COMPLEX_POTION;
            }
            else
            {
                iStartItemType = ITEM_LARGE_HEALING_POTION; iEndItemType = ITEM_APPLE;
            }
        }
        break;
    case HOTKEY_W:
        if (GetHotKeyCommonItem(iType, iStartItemType, iEndItemType) == false)
        {
            if (m_iHotKeyItemType[iType] >= ITEM_APPLE && m_iHotKeyItemType[iType] <= ITEM_LARGE_HEALING_POTION)
            {
                iStartItemType = ITEM_LARGE_HEALING_POTION; iEndItemType = ITEM_APPLE;
            }
            else
            {
                iStartItemType = ITEM_LARGE_MANA_POTION; iEndItemType = ITEM_SMALL_MANA_POTION;
            }
        }
        break;
    case HOTKEY_E:
        if (GetHotKeyCommonItem(iType, iStartItemType, iEndItemType) == false)
        {
            if (m_iHotKeyItemType[iType] >= ITEM_APPLE && m_iHotKeyItemType[iType] <= ITEM_LARGE_HEALING_POTION)
            {
                iStartItemType = ITEM_LARGE_HEALING_POTION; iEndItemType = ITEM_APPLE;
            }
            else if (m_iHotKeyItemType[iType] >= ITEM_SMALL_MANA_POTION && m_iHotKeyItemType[iType] <= ITEM_LARGE_MANA_POTION)
            {
                iStartItemType = ITEM_LARGE_MANA_POTION; iEndItemType = ITEM_SMALL_MANA_POTION;
            }
            else
            {
                iStartItemType = ITEM_ANTIDOTE; iEndItemType = ITEM_ANTIDOTE;
            }
        }
        break;
    case HOTKEY_R:
        if (GetHotKeyCommonItem(iType, iStartItemType, iEndItemType) == false)
        {
            if (m_iHotKeyItemType[iType] >= ITEM_APPLE && m_iHotKeyItemType[iType] <= ITEM_LARGE_HEALING_POTION)
            {
                iStartItemType = ITEM_LARGE_HEALING_POTION; iEndItemType = ITEM_APPLE;
            }
            else if (m_iHotKeyItemType[iType] >= ITEM_SMALL_MANA_POTION && m_iHotKeyItemType[iType] <= ITEM_LARGE_MANA_POTION)
            {
                iStartItemType = ITEM_LARGE_MANA_POTION; iEndItemType = ITEM_SMALL_MANA_POTION;
            }
            else
            {
                iStartItemType = ITEM_LARGE_SHIELD_POTION; iEndItemType = ITEM_SMALL_SHIELD_POTION;
            }
        }
        break;
    }

    int iItemCount = 0;
    ITEM* pItem = NULL;

    int iNumberofItems = g_pMyInventory->GetInventoryCtrl()->GetNumberOfItems();
    for (i = iStartItemType; i >= iEndItemType; --i)
    {
        if (bItemCount)
        {
            for (j = 0; j < iNumberofItems; ++j)
            {
                pItem = g_pMyInventory->GetInventoryCtrl()->GetItem(j);
                if (pItem == NULL)
                {
                    continue;
                }

                if (
                    (pItem->Type == i && pItem->Level == m_iHotKeyItemLevel[iType])
                    || (pItem->Type == i && (pItem->Type >= ITEM_APPLE && pItem->Type <= ITEM_LARGE_HEALING_POTION))
                    )
                {
                    if (pItem->Type == ITEM_ALE
                        || pItem->Type == ITEM_TOWN_PORTAL_SCROLL
                        || pItem->Type == ITEM_POTION + 20
                        )
                    {
                        iItemCount++;
                    }
                    else
                    {
                        iItemCount += pItem->Durability;
                    }
                }
            }
        }
        else
        {
            int iIndex = -1;
            if (i >= ITEM_APPLE && i <= ITEM_LARGE_HEALING_POTION)
            {
                iIndex = g_pMyInventory->FindItemReverseIndex(i);
            }
            else
            {
                iIndex = g_pMyInventory->FindItemReverseIndex(i, m_iHotKeyItemLevel[iType]);
            }

            if (-1 != iIndex)
            {
                pItem = g_pMyInventory->FindItem(iIndex);
                if ((pItem->Type != ITEM_SIEGE_POTION
                    && pItem->Type != ITEM_TOWN_PORTAL_SCROLL
                    && pItem->Type != ITEM_POTION + 20)
                    || pItem->Level == m_iHotKeyItemLevel[iType]
                    )
                {
                    return iIndex;
                }
            }
        }
    }

    if (bItemCount == true)
    {
        return iItemCount;
    }

    return -1;
}

bool SEASON3B::CNewUIItemHotKey::GetHotKeyCommonItem(IN int iHotKey, OUT int& iStart, OUT int& iEnd)
{
    switch (m_iHotKeyItemType[iHotKey])
    {
    case ITEM_SIEGE_POTION:
    case ITEM_ANTIDOTE:
    case ITEM_ALE:
    case ITEM_TOWN_PORTAL_SCROLL:
    case ITEM_POTION + 20:
    case ITEM_JACK_OLANTERN_BLESSINGS:
    case ITEM_JACK_OLANTERN_WRATH:
    case ITEM_JACK_OLANTERN_CRY:
    case ITEM_JACK_OLANTERN_FOOD:
    case ITEM_JACK_OLANTERN_DRINK:
    case ITEM_POTION + 70:
    case ITEM_POTION + 71:
    case ITEM_POTION + 78:
    case ITEM_POTION + 79:
    case ITEM_POTION + 80:
    case ITEM_POTION + 81:
    case ITEM_POTION + 82:
    case ITEM_POTION + 94:
    case ITEM_CHERRY_BLOSSOM_WINE:
    case ITEM_CHERRY_BLOSSOM_RICE_CAKE:
    case ITEM_CHERRY_BLOSSOM_FLOWER_PETAL:
    case ITEM_POTION + 133:
        if (m_iHotKeyItemType[iHotKey] != ITEM_POTION + 20 || m_iHotKeyItemLevel[iHotKey] == 0)
        {
            iStart = iEnd = m_iHotKeyItemType[iHotKey];
            return true;
        }
        break;
    default:
        if (m_iHotKeyItemType[iHotKey] >= ITEM_SMALL_SHIELD_POTION && m_iHotKeyItemType[iHotKey] <= ITEM_LARGE_SHIELD_POTION)
        {
            iStart = ITEM_LARGE_SHIELD_POTION; iEnd = ITEM_SMALL_SHIELD_POTION;
            return true;
        }
        else if (m_iHotKeyItemType[iHotKey] >= ITEM_SMALL_COMPLEX_POTION && m_iHotKeyItemType[iHotKey] <= ITEM_LARGE_COMPLEX_POTION)
        {
            iStart = ITEM_LARGE_COMPLEX_POTION; iEnd = ITEM_SMALL_COMPLEX_POTION;
            return true;
        }
        break;
    }
    return false;
}

int SEASON3B::CNewUIItemHotKey::GetHotKeyItemCount(int iType)
{
    return 0;
}

void SEASON3B::CNewUIItemHotKey::SetHotKey(int iHotKey, int iItemType, int iItemLevel)
{
    if (iHotKey != -1 && CNewUIMyInventory::CanRegisterItemHotKey(iItemType) == true
        )
    {
        m_iHotKeyItemType[iHotKey] = iItemType;
        m_iHotKeyItemLevel[iHotKey] = iItemLevel;
    }
    else
    {
        m_iHotKeyItemType[iHotKey] = -1;
        m_iHotKeyItemLevel[iHotKey] = 0;
    }
}

int SEASON3B::CNewUIItemHotKey::GetHotKey(int iHotKey)
{
    if (iHotKey != -1)
    {
        return m_iHotKeyItemType[iHotKey];
    }

    return -1;
}

int SEASON3B::CNewUIItemHotKey::GetHotKeyLevel(int iHotKey)
{
    if (iHotKey != -1)
    {
        return m_iHotKeyItemLevel[iHotKey];
    }

    return 0;
}

void SEASON3B::CNewUIItemHotKey::RenderItems()
{
    if (g_MobaLevel > 0)
    {
        UI::Moba::BarSlots::Render3D();
        return;
    }

    float x, y, width, height;

    for (int i = 0; i < HOTKEY_COUNT; ++i)
    {
        int iIndex = GetHotKeyItemIndex(i);
        if (iIndex != -1)
        {
            ITEM* pItem = g_pMyInventory->FindItem(iIndex);
            if (pItem)
            {
                x = 10 + (i * 38); y = 443; width = 20; height = 20;
                RenderItem3D(x, y, width, height, pItem->Type, pItem->Level, 0, 0);
            }
        }
    }
}

void SEASON3B::CNewUIItemHotKey::RenderItemCount()
{
    if (g_MobaLevel > 0)
    {
        UI::Moba::BarSlots::RenderCounts();
        return;
    }

    float x, y, width, height;

    glColor4f(1.f, 1.f, 1.f, 1.f);

    for (int i = 0; i < HOTKEY_COUNT; ++i)
    {
        int iCount = GetHotKeyItemIndex(i, true);
        if (iCount > 0)
        {
            x = 30 + (i * 38); y = 457; width = 8; height = 9;
            SEASON3B::RenderNumber(x, y, iCount);
        }
    }
}

void SEASON3B::CNewUIItemHotKey::UseItemRButton()
{
    if (g_MobaLevel > 0)
    {
        return;
    }

    int x, y, width, height;

    for (int i = 0; i < HOTKEY_COUNT; ++i)
    {
        x = 10 + (i * 38); y = 445; width = 20; height = 20;
        if (SEASON3B::CheckMouseIn(x, y, width, height) == true)
        {
            if (MouseRButtonPush)
            {
                MouseRButtonPush = false;
                int iIndex = GetHotKeyItemIndex(i);
                if (iIndex != -1)
                {
                    SendRequestUse(iIndex, 0);
                    break;
                }
            }
        }
    }
}

SEASON3B::CNewUISkillList::CNewUISkillList()
{
    m_pNewUIMng = NULL;
    Reset();
}

SEASON3B::CNewUISkillList::~CNewUISkillList()
{
    Release();
}

bool SEASON3B::CNewUISkillList::Create(CNewUIManager* pNewUIMng, CNewUI3DRenderMng* pNewUI3DRenderMng)
{
    if (NULL == pNewUIMng)
        return false;

    m_pNewUIMng = pNewUIMng;
    m_pNewUIMng->AddUIObj(SEASON3B::INTERFACE_SKILL_LIST, this);

    m_pNewUI3DRenderMng = pNewUI3DRenderMng;

    LoadImages();

    Show(true);

    return true;
}

void SEASON3B::CNewUISkillList::Release()
{
    if (m_pNewUI3DRenderMng)
    {
        m_pNewUI3DRenderMng->DeleteUI2DEffectObject(UI2DEffectCallback);
    }

    UnloadImages();

    if (m_pNewUIMng)
    {
        m_pNewUIMng->RemoveUIObj(this);
        m_pNewUIMng = NULL;
    }
}

void SEASON3B::CNewUISkillList::Reset()
{
    m_bSkillList = false;
    m_bHotKeySkillListUp = false;

    m_bRenderSkillInfo = false;
    m_iRenderSkillInfoType = 0;
    m_iRenderSkillInfoPosX = 0;
    m_iRenderSkillInfoPosY = 0;

    for (int i = 0; i < SKILLHOTKEY_COUNT; ++i)
    {
        m_iHotKeySkillType[i] = -1;
    }

    s_mobaBarFilled = false;
    m_EventState = EVENT_NONE;
}

void SEASON3B::CNewUISkillList::LoadImages()
{
    LoadBitmap(L"Interface\\newui_skill.jpg", IMAGE_SKILL1, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_skill2.jpg", IMAGE_SKILL2, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_command.jpg", IMAGE_COMMAND, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_skillbox.jpg", IMAGE_SKILLBOX, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_skillbox2.jpg", IMAGE_SKILLBOX_USE, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_non_skill.jpg", IMAGE_NON_SKILL1, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_non_skill2.jpg", IMAGE_NON_SKILL2, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_non_command.jpg", IMAGE_NON_COMMAND, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_skill3.jpg", IMAGE_SKILL3, GL_LINEAR);
    LoadBitmap(L"Interface\\newui_non_skill3.jpg", IMAGE_NON_SKILL3, GL_LINEAR);
}

void SEASON3B::CNewUISkillList::UnloadImages()
{
    DeleteBitmap(IMAGE_SKILL1);
    DeleteBitmap(IMAGE_SKILL2);
    DeleteBitmap(IMAGE_COMMAND);
    DeleteBitmap(IMAGE_SKILLBOX);
    DeleteBitmap(IMAGE_SKILLBOX_USE);
    DeleteBitmap(IMAGE_NON_SKILL1);
    DeleteBitmap(IMAGE_NON_SKILL2);
    DeleteBitmap(IMAGE_NON_COMMAND);
    DeleteBitmap(IMAGE_SKILL3);
    DeleteBitmap(IMAGE_NON_SKILL3);
}

// MOBA: the skill window is a grid that opens above the upper row of the action bar (the minimap sits to the right of it).
static constexpr int MOBA_ATTACK_KEYS = 4;   // the attacks of the loadout go to Q W E R in the MOBA preset
static constexpr float MOBA_WINDOW_BASE_Y = 347.f;
static constexpr float MOBA_WINDOW_X = 4.f;
static constexpr float MOBA_WINDOW_STEP_X = 34.f;
static constexpr int MOBA_WINDOW_COLUMNS = 14;

bool SEASON3B::CNewUISkillList::UpdateMouseEvent()
{
#ifdef MOD_SKILLLIST_UPDATEMOUSE_BLOCK
    if (GFxProcess::GetInstancePtr()->GetUISelect() == 1)
    {
        return true;
    }
#endif //MOD_SKILLLIST_UPDATEMOUSE_BLOCK

    if (g_isCharacterBuff((&Hero->Object), eBuff_DuelWatch))
    {
        m_bSkillList = false;
        return true;
    }

    BYTE bySkillNumber = CharacterAttribute->SkillNumber;
    BYTE bySkillMasterNumber = CharacterAttribute->SkillMasterNumber;

    float x, y, width, height;

    m_bRenderSkillInfo = false;

    if (bySkillNumber <= 0)
    {
        return true;
    }

    // Custom MOBA game mode: click a "+" box (drawn over each skill) to spend a champion
    // skill point on that skill - on the bottom bar (always) or the skill window.
    if (MouseLButtonPush)
    {
        for (int b = 0; b < m_MobaBarPlusBoxCount; ++b)
        {
            const MobaPlusBox& box = m_MobaBarPlusBox[b];
            if (SEASON3B::CheckMouseIn(box.x, box.y, box.w, box.h))
            {
                SendMobaSkillUp(box.skillNumber);
                PlayBuffer(SOUND_CLICK01);
                return false;
            }
        }

        if (m_bSkillList)
        {
            for (int b = 0; b < m_MobaPlusBoxCount; ++b)
            {
                const MobaPlusBox& box = m_MobaPlusBox[b];
                if (SEASON3B::CheckMouseIn(box.x, box.y, box.w, box.h))
                {
                    SendMobaSkillUp(box.skillNumber);
                    PlayBuffer(SOUND_CLICK01);
                    return false;
                }
            }
        }
    }

    // Custom MOBA game mode: the action bar has 17 slots (see MobaBarSlots.h). Handle click-to-use, drag slot->slot to swap, a drop from the skill window
    // or from the inventory, and dragging a slot out of the bar to empty it; then swallow the event so the vanilla 5-slot bar handler below never sees a MOBA slot.
    if (g_MobaLevel > 0)
    {
        const int iHovBar = UI::Moba::BarSlots::SlotAt();

        if (DropPickedItemOnBar(iHovBar))
        {
            return false;
        }

        // Release of a skill-window -> bar drag (vanilla left the window skill index
        // in m_iRenderSkillInfoType and the state in EVENT_BTN_DOWN_SKILLLIST).
        if (m_EventState == EVENT_BTN_DOWN_SKILLLIST && MouseLButtonPush == false
            && iHovBar >= 0 && m_iRenderSkillInfoType >= 0 && m_iRenderSkillInfoType < MAX_MAGIC)
        {
            const WORD wDrop = CharacterAttribute->Skill[m_iRenderSkillInfoType];
            if (wDrop != 0 && (wDrop < AT_SKILL_STUN || wDrop > AT_SKILL_REMOVAL_BUFF))
            {
                PlaceOnBar(iHovBar, { UI::Moba::BarSlots::Kind::Skill, (int)wDrop, 0 });
                m_EventState = EVENT_NONE;
                m_iMobaBarDragFrom = -1;
                PlayBuffer(SOUND_CLICK01);
                return false;
            }
        }

        // Release of a bar -> bar drag.
        if (m_iMobaBarDragFrom >= 0 && MouseLButtonPush == false)
        {
            const int iFrom = m_iMobaBarDragFrom;
            m_iMobaBarDragFrom = -1;
            const UI::Moba::BarSlots::Action dragged = BarActionAt(iFrom);

            if (iHovBar >= 0 && iHovBar != iFrom)
            {
                SwapBarSlots(iFrom, iHovBar);
                PlayBuffer(SOUND_CLICK01);
                return false;
            }

            // Released on the same slot: a plain click -> use it (a skill becomes the current one).
            if (iHovBar == iFrom)
            {
                if (dragged.kind == UI::Moba::BarSlots::Kind::None)
                {
                    return false;
                }
                UseBarSlot(iFrom);
                PlayBuffer(SOUND_CLICK01);
                return false;
            }

            // Released outside the bar: the skill or potion leaves it (the ward and the sweeper stay).
            if (dragged.kind != UI::Moba::BarSlots::Kind::Ward && dragged.kind != UI::Moba::BarSlots::Kind::Sweeper)
            {
                SetBarAction(iFrom, UI::Moba::BarSlots::Action());
                PlayBuffer(SOUND_CLICK01);
            }
            return true;
        }

        // While a skill or potion is being dragged (button held) nothing under the mouse may get the click: otherwise passing over
        // the world makes the hero walk there.
        if (MouseLButtonPush == true && (m_iMobaBarDragFrom >= 0 || m_EventState == EVENT_BTN_DOWN_SKILLLIST))
        {
            return false;
        }

        if (iHovBar >= 0)
        {
            const UI::Moba::BarSlots::Action hovered = BarActionAt(iHovBar);

            // Press on a populated slot begins a drag.
            if (MouseLButtonPush == true && m_iMobaBarDragFrom < 0
                && m_EventState == EVENT_NONE && hovered.kind != UI::Moba::BarSlots::Kind::None)
            {
                m_iMobaBarDragFrom = iHovBar;
                return false;
            }

            // Hover a skill -> tooltip.
            if (hovered.kind == UI::Moba::BarSlots::Kind::Skill && m_EventState == EVENT_NONE)
            {
                const UI::Moba::BarSlots::Rect r = UI::Moba::BarSlots::SlotRect(iHovBar);
                m_bRenderSkillInfo = true;
                m_iRenderSkillInfoType = BarSkillIndexAt(iHovBar);
                m_iRenderSkillInfoPosX = (int)r.x - 5;
                m_iRenderSkillInfoPosY = (int)r.y;
            }

            // Any mouse activity over the bar is ours: don't let the vanilla
            // 5-slot handler (same x range for slots 1-5) also act on it.
            return false;
        }
    }

    x = 385.f; y = 431.f; width = 32.f; height = 38.f;
    if (m_EventState == EVENT_NONE && MouseLButtonPush == false
        && SEASON3B::CheckMouseIn(x, y, width, height) == true)
    {
        m_EventState = EVENT_BTN_HOVER_CURRENTSKILL;
        return true;
    }
    if (m_EventState == EVENT_BTN_HOVER_CURRENTSKILL && MouseLButtonPush == false
        && SEASON3B::CheckMouseIn(x, y, width, height) == false)
    {
        m_EventState = EVENT_NONE;
        return true;
    }
    if (m_EventState == EVENT_BTN_HOVER_CURRENTSKILL && (MouseLButtonPush == true || MouseLButtonDBClick == true)
        && SEASON3B::CheckMouseIn(x, y, width, height) == true)
    {
        m_EventState = EVENT_BTN_DOWN_CURRENTSKILL;
        return false;
    }
    if (m_EventState == EVENT_BTN_DOWN_CURRENTSKILL)
    {
        if (MouseLButtonPush == false && MouseLButtonDBClick == false)
        {
            if (SEASON3B::CheckMouseIn(x, y, width, height) == true)
            {
                m_bSkillList = !m_bSkillList;
                PlayBuffer(SOUND_CLICK01);
                m_EventState = EVENT_NONE;
                return false;
            }
            m_EventState = EVENT_NONE;
            return true;
        }
    }

    if (m_EventState == EVENT_BTN_HOVER_CURRENTSKILL)
    {
        m_bRenderSkillInfo = true;
        m_iRenderSkillInfoType = Hero->CurrentSkill;
        m_iRenderSkillInfoPosX = x - 5;
        m_iRenderSkillInfoPosY = y;

        return false;
    }
    else if (m_EventState == EVENT_BTN_DOWN_CURRENTSKILL)
    {
        return false;
    }

    x = 222.f; y = 431.f; width = 32.f * 5.f; height = 38.f;
    if (m_EventState == EVENT_NONE && MouseLButtonPush == false
        && SEASON3B::CheckMouseIn(x, y, width, height) == true)
    {
        m_EventState = EVENT_BTN_HOVER_SKILLHOTKEY;
        return true;
    }
    if (m_EventState == EVENT_BTN_HOVER_SKILLHOTKEY && MouseLButtonPush == false
        && SEASON3B::CheckMouseIn(x, y, width, height) == false)
    {
        m_EventState = EVENT_NONE;
        return true;
    }
    if (m_EventState == EVENT_BTN_HOVER_SKILLHOTKEY && MouseLButtonPush == true
        && SEASON3B::CheckMouseIn(x, y, width, height) == true)
    {
        m_EventState = EVENT_BTN_DOWN_SKILLHOTKEY;
        return false;
    }

    x = 190.f; y = 431.f; width = 32.f; height = 38.f;
    int iStartIndex = (m_bHotKeySkillListUp == true) ? 6 : 1;
    for (int i = 0, iIndex = iStartIndex; i < 5; ++i, iIndex++)
    {
        x += width;

        if (iIndex == 10)
        {
            iIndex = 0;
        }
        if (SEASON3B::CheckMouseIn(x, y, width, height) == true)
        {
            if (m_iHotKeySkillType[iIndex] == -1)
            {
                if (m_EventState == EVENT_BTN_HOVER_SKILLHOTKEY)
                {
                    m_bRenderSkillInfo = false;
                    m_iRenderSkillInfoType = -1;
                }
                if (m_EventState == EVENT_BTN_DOWN_SKILLHOTKEY && MouseLButtonPush == false)
                {
                    m_EventState = EVENT_NONE;
                }
                continue;
            }

            WORD bySkillType = CharacterAttribute->Skill[m_iHotKeySkillType[iIndex]];

            if (bySkillType == 0 || (bySkillType >= AT_SKILL_STUN && bySkillType <= AT_SKILL_REMOVAL_BUFF))
                continue;

            BYTE bySkillUseType = SkillAttribute[bySkillType].SkillUseType;

            if (bySkillUseType == SKILL_USE_TYPE_MASTERLEVEL)
            {
                continue;
            }

            if (m_EventState == EVENT_BTN_HOVER_SKILLHOTKEY)
            {
                m_bRenderSkillInfo = true;
                m_iRenderSkillInfoType = m_iHotKeySkillType[iIndex];
                m_iRenderSkillInfoPosX = x - 5;
                m_iRenderSkillInfoPosY = y;
                return true;
            }
            if (m_EventState == EVENT_BTN_DOWN_SKILLHOTKEY)
            {
                if (MouseLButtonPush == false)
                {
                    if (m_iRenderSkillInfoType == m_iHotKeySkillType[iIndex])
                    {
                        m_EventState = EVENT_NONE;
                        m_wHeroPriorSkill = CharacterAttribute->Skill[Hero->CurrentSkill];
                        Hero->CurrentSkill = m_iHotKeySkillType[iIndex];
                        PlayBuffer(SOUND_CLICK01);
                        return false;
                    }
                    else
                    {
                        m_EventState = EVENT_NONE;
                    }
                }
            }
        }
    }

    x = 222.f; y = 431.f; width = 32.f * 5.f; height = 38.f;
    if (m_EventState == EVENT_BTN_DOWN_SKILLHOTKEY)
    {
        if (MouseLButtonPush == false && SEASON3B::CheckMouseIn(x, y, width, height) == false)
        {
            m_EventState = EVENT_NONE;
            return true;
        }
        return false;
    }

    if (m_bSkillList == false)
        return true;

    WORD bySkillType = 0;

    int iSkillCount = 0;
    bool bMouseOnSkillList = false;

    x = 385.f; y = (g_MobaLevel > 0) ? (MOBA_WINDOW_BASE_Y - CMobaPetHud::ReservedHeight()) : 390.f;   width = 32; height = 38;
    const float mobaBaseY = y;
    float fOrigX = 385.f;

    EVENT_STATE PrevEventState = m_EventState;

    for (int i = 0; i < MAX_MAGIC; ++i)
    {
        bySkillType = CharacterAttribute->Skill[i];

        if (bySkillType == 0 || (bySkillType >= AT_SKILL_STUN && bySkillType <= AT_SKILL_REMOVAL_BUFF))
            continue;

        BYTE bySkillUseType = SkillAttribute[bySkillType].SkillUseType;

        if (bySkillUseType == SKILL_USE_TYPE_MASTERLEVEL)
        {
            continue;
        }

        if (iSkillCount == 18)
        {
            y -= height;
        }

        if (iSkillCount < 14)
        {
            int iRemainder = iSkillCount % 2;
            int iQuotient = iSkillCount / 2;

            if (iRemainder == 0)
            {
                x = fOrigX + iQuotient * width;
            }
            else
            {
                x = fOrigX - (iQuotient + 1) * width;
            }
        }
        else if (iSkillCount >= 14 && iSkillCount < 18)
        {
            x = fOrigX - (8 * width) - ((iSkillCount - 14) * width);
        }
        else
        {
            x = fOrigX - (12 * width) + ((iSkillCount - 17) * width);
        }

        if (g_MobaLevel > 0)
        {
            x = MOBA_WINDOW_X + (iSkillCount % MOBA_WINDOW_COLUMNS) * MOBA_WINDOW_STEP_X;   // MOBA: a plain grid, rows growing upward
            y = mobaBaseY - (iSkillCount / MOBA_WINDOW_COLUMNS) * height;
        }

        iSkillCount++;

        if (SEASON3B::CheckMouseIn(x, y, width, height) == true)
        {
            bMouseOnSkillList = true;
            if (m_EventState == EVENT_NONE && MouseLButtonPush == false)
            {
                m_EventState = EVENT_BTN_HOVER_SKILLLIST;
                break;
            }
        }

        if (m_EventState == EVENT_BTN_HOVER_SKILLLIST && MouseLButtonPush == true
            && SEASON3B::CheckMouseIn(x, y, width, height) == true)
        {
            m_EventState = EVENT_BTN_DOWN_SKILLLIST;
            break;
        }

        if (m_EventState == EVENT_BTN_HOVER_SKILLLIST && MouseLButtonPush == false
            && SEASON3B::CheckMouseIn(x, y, width, height) == true)
        {
            m_bRenderSkillInfo = true;
            m_iRenderSkillInfoType = i;
            m_iRenderSkillInfoPosX = x;
            m_iRenderSkillInfoPosY = y;
        }

        if (m_EventState == EVENT_BTN_DOWN_SKILLLIST && MouseLButtonPush == false
            && m_iRenderSkillInfoType == i && SEASON3B::CheckMouseIn(x, y, width, height) == true)
        {
            m_EventState = EVENT_NONE;

            m_wHeroPriorSkill = CharacterAttribute->Skill[Hero->CurrentSkill];

            Hero->CurrentSkill = i;
            m_bSkillList = false;

            PlayBuffer(SOUND_CLICK01);
            return false;
        }
    }

    if (PrevEventState != m_EventState)
    {
        if (m_EventState == EVENT_NONE || m_EventState == EVENT_BTN_HOVER_SKILLLIST)
            return true;
        return false;
    }

    if (Hero->m_pPet != NULL)
    {
        x = 353.f; y = 352; width = 32; height = 38;
        for (int i = AT_PET_COMMAND_DEFAULT; i < AT_PET_COMMAND_END; ++i)
        {
            if (SEASON3B::CheckMouseIn(x, y, width, height) == true)
            {
                bMouseOnSkillList = true;

                if (m_EventState == EVENT_NONE && MouseLButtonPush == false)
                {
                    m_EventState = EVENT_BTN_HOVER_SKILLLIST;
                    return true;
                }
                if (m_EventState == EVENT_BTN_HOVER_SKILLLIST && MouseLButtonPush == true)
                {
                    m_EventState = EVENT_BTN_DOWN_SKILLLIST;
                    return false;
                }

                if (m_EventState == EVENT_BTN_HOVER_SKILLLIST)
                {
                    m_bRenderSkillInfo = true;
                    m_iRenderSkillInfoType = i;
                    m_iRenderSkillInfoPosX = x;
                    m_iRenderSkillInfoPosY = y;
                }
                if (m_EventState == EVENT_BTN_DOWN_SKILLLIST && MouseLButtonPush == false
                    && m_iRenderSkillInfoType == i)
                {
                    m_EventState = EVENT_NONE;

                    m_wHeroPriorSkill = CharacterAttribute->Skill[Hero->CurrentSkill];

                    Hero->CurrentSkill = i;
                    m_bSkillList = false;
                    PlayBuffer(SOUND_CLICK01);
                    return false;
                }
            }
            x += width;
        }
    }

    if (bMouseOnSkillList == false && m_EventState == EVENT_BTN_HOVER_SKILLLIST)
    {
        m_EventState = EVENT_NONE;
        return true;
    }
    if (bMouseOnSkillList == false && MouseLButtonPush == false
        && m_EventState == EVENT_BTN_DOWN_SKILLLIST)
    {
        m_EventState = EVENT_NONE;
        return false;
    }
    if (m_EventState == EVENT_BTN_DOWN_SKILLLIST)
    {
        if (MouseLButtonPush == false)
        {
            m_EventState = EVENT_NONE;
            return true;
        }
        return false;
    }

    return true;
}

bool SEASON3B::CNewUISkillList::UpdateKeyEvent()
{
    // Custom MOBA game mode: K toggles the skill window (to spend champion skill points).
    // Only active in a match. (S / P are taken by the personal shop / party.)
    if (g_MobaLevel > 0 && SEASON3B::IsPress('K'))
    {
        m_bSkillList = !m_bSkillList;
        PlayBuffer(SOUND_CLICK01);
    }

    // MOBA: the Ctrl tap that takes a disconnected teammate, and (while controlling him) the number keys cast HIS skills instead of the hero's.
    if (g_MobaLevel > 0 && !g_pChatInputBox->HaveFocus() && (World::Moba::Puppet::UpdateKeys() || World::Moba::Summon::UpdateKeys()))
    {
        return false;
    }

    // MOBA shop: while a quantity is being typed the number keys are digits, not skill slots.
    const bool typingQuantity = UI::Moba::ShopPanel::TypingQuantity();
    for (int i = 0; i < 9 && !typingQuantity; ++i)
    {
        if (SEASON3B::IsPress('1' + i))
        {
            if (g_MobaLevel > 0)
            {
                UseBarSlot(i);
            }
            else
            {
                UseHotKey(i + 1);
            }
        }
    }

    // MOBA: the side slots Q W E R D F Y T. Near a fountain or a totem the key F is the capture, so its slot does nothing there.
    if (g_MobaLevel > 0 && !typingQuantity && !g_pChatInputBox->HaveFocus())
    {
        const int side = UI::Moba::BarSlots::SideSlotPressed();
        if (side != UI::Moba::BarSlots::NO_SLOT && !(UI::Moba::BarSlots::KeyOf(side) == 'F' && IsNearMobaFountain()))
        {
            UseBarSlot(side);
            return false;
        }
    }

    if (!typingQuantity && SEASON3B::IsPress('0'))
    {
        UseHotKey(0);
    }

    if (m_EventState == EVENT_BTN_HOVER_SKILLLIST)
    {
        if (SEASON3B::IsRepeat(VK_CONTROL))
        {
            for (int i = 0; i < 9; ++i)
            {
                if (SEASON3B::IsPress('1' + i))
                {
                    SetHotKey(i + 1, m_iRenderSkillInfoType);

                    return false;
                }
            }

            if (SEASON3B::IsPress('0'))
            {
                SetHotKey(0, m_iRenderSkillInfoType);

                return false;
            }
        }
    }

    if (SEASON3B::IsRepeat(VK_SHIFT))
    {
        for (int i = 0; i < 4; ++i)
        {
            if (SEASON3B::IsPress('1' + i))
            {
                Hero->CurrentSkill = AT_PET_COMMAND_DEFAULT + i;
                return false;
            }
        }
    }

    return true;
}

bool SEASON3B::CNewUISkillList::IsArrayUp(BYTE bySkill)
{
    for (int i = 0; i < SKILLHOTKEY_COUNT; ++i)
    {
        if (m_iHotKeySkillType[i] == bySkill)
        {
            if (i == 0 || i > 5)
            {
                return true;
            }
            else
            {
                return false;
            }
        }
    }

    return false;
}

bool SEASON3B::CNewUISkillList::IsArrayIn(BYTE bySkill)
{
    for (int i = 0; i < SKILLHOTKEY_COUNT; ++i)
    {
        if (m_iHotKeySkillType[i] == bySkill)
        {
            return true;
        }
    }

    return false;
}

void SEASON3B::CNewUISkillList::SetHotKey(int iHotKey, int iSkillType)
{
    for (int i = 0; i < SKILLHOTKEY_COUNT; ++i)
    {
        if (m_iHotKeySkillType[i] == iSkillType)
        {
            m_iHotKeySkillType[i] = -1;
            break;
        }
    }

    m_iHotKeySkillType[iHotKey] = iSkillType;
}

int SEASON3B::CNewUISkillList::GetHotKey(int iHotKey)
{
    return m_iHotKeySkillType[iHotKey];
}

int SEASON3B::CNewUISkillList::GetSkillIndex(int iSkillType)
{
    // special handling for skills with different skill id for the trigger
    if (iSkillType == AT_SKILL_NOVA_BEGIN)
    {
        iSkillType = AT_SKILL_NOVA;
    }

    int iReturn = -1;
    for (int i = 0; i < MAX_MAGIC; ++i)
    {
        if (CharacterAttribute->Skill[i] == iSkillType)
        {
            iReturn = i;
            break;
        }
    }

    return iReturn;
}

void SEASON3B::CNewUISkillList::UseHotKey(int iHotKey)
{
    UseSkillIndex(m_iHotKeySkillType[iHotKey]);
}

void SEASON3B::CNewUISkillList::UseSkillIndex(int iSkillIndex)
{
    if (iSkillIndex != -1)
    {
        if (iSkillIndex >= AT_PET_COMMAND_DEFAULT && iSkillIndex < AT_PET_COMMAND_END)
        {
            if (Hero->m_pPet == NULL)
            {
                return;
            }
        }

        auto wHotKeySkill = CharacterAttribute->Skill[iSkillIndex];

        if (wHotKeySkill == 0)
        {
            return;
        }

        m_wHeroPriorSkill = CharacterAttribute->Skill[Hero->CurrentSkill];

        Hero->CurrentSkill = iSkillIndex;

        auto bySkill = CharacterAttribute->Skill[Hero->CurrentSkill];

        if (
            g_pOption->IsAutoAttack() == true
            && gMapManager.WorldActive != WD_6STADIUM
            && gMapManager.InChaosCastle() == false
            && (bySkill == AT_SKILL_TELEPORT || bySkill == AT_SKILL_TELEPORT_ALLY))
        {
            SelectedCharacter = -1;
            Attacking = -1;
        }
    }
}

// ---- MOBA action bar: the skills of the numbered slots live in m_iHotKeySkillType (positions of CharacterAttribute->Skill[]), everything else in MobaBarSlots. ----

int SEASON3B::CNewUISkillList::BarSkillIndexAt(int slot) const
{
    using UI::Moba::BarSlots::Action;
    using UI::Moba::BarSlots::Kind;
    using UI::Moba::BarSlots::IsSide;
    using UI::Moba::BarSlots::Stored;
    using UI::Moba::BarSlots::SetStored;
    using UI::Moba::BarSlots::CanHoldItem;
    using UI::Moba::BarSlots::NUMBERED_COUNT;
    using UI::Moba::BarSlots::SLOT_COUNT;
    using UI::Moba::BarSlots::NO_SLOT;
    if (!IsSide(slot))
    {
        return (slot >= 0 && slot < NUMBERED_COUNT) ? m_iHotKeySkillType[slot + 1] : -1;
    }

    const Action& stored = Stored(slot);
    if (stored.kind != Kind::Skill)
    {
        return -1;
    }
    for (int i = 0; i < MAX_MAGIC; ++i)
    {
        if (CharacterAttribute->Skill[i] == stored.value)
        {
            return i;
        }
    }
    return -1;
}

UI::Moba::BarSlots::Action SEASON3B::CNewUISkillList::BarActionAt(int slot) const
{
    using UI::Moba::BarSlots::Action;
    using UI::Moba::BarSlots::Kind;
    using UI::Moba::BarSlots::IsSide;
    using UI::Moba::BarSlots::Stored;
    using UI::Moba::BarSlots::SetStored;
    using UI::Moba::BarSlots::CanHoldItem;
    using UI::Moba::BarSlots::NUMBERED_COUNT;
    using UI::Moba::BarSlots::SLOT_COUNT;
    using UI::Moba::BarSlots::NO_SLOT;
    if (!IsSide(slot) && slot >= 0 && slot < NUMBERED_COUNT && m_iHotKeySkillType[slot + 1] != -1)
    {
        return { Kind::Skill, (int)CharacterAttribute->Skill[m_iHotKeySkillType[slot + 1]], 0 };
    }
    return Stored(slot);
}

void SEASON3B::CNewUISkillList::SetBarAction(int slot, const UI::Moba::BarSlots::Action& action)
{
    using UI::Moba::BarSlots::Action;
    using UI::Moba::BarSlots::Kind;
    using UI::Moba::BarSlots::IsSide;
    using UI::Moba::BarSlots::Stored;
    using UI::Moba::BarSlots::SetStored;
    using UI::Moba::BarSlots::CanHoldItem;
    using UI::Moba::BarSlots::NUMBERED_COUNT;
    using UI::Moba::BarSlots::SLOT_COUNT;
    using UI::Moba::BarSlots::NO_SLOT;
    if (!IsSide(slot))
    {
        m_iHotKeySkillType[slot + 1] = (action.kind == Kind::Skill) ? GetSkillIndex(action.value) : -1;
        SetStored(slot, action.kind == Kind::Skill ? Action() : action);
        return;
    }
    SetStored(slot, action);
}

void SEASON3B::CNewUISkillList::SwapBarSlots(int slotA, int slotB)
{
    const UI::Moba::BarSlots::Action a = BarActionAt(slotA);
    const UI::Moba::BarSlots::Action b = BarActionAt(slotB);
    SetBarAction(slotA, b);
    SetBarAction(slotB, a);
}

// Puts something dragged from outside the bar (the skill window, the inventory) in a slot. A skill lives in one slot only. The ward and the sweeper are
// never lost: when the drop would replace one it goes to the first empty slot (and the drop is refused when there is none).
bool SEASON3B::CNewUISkillList::PlaceOnBar(int slot, const UI::Moba::BarSlots::Action& action)
{
    using UI::Moba::BarSlots::Action;
    using UI::Moba::BarSlots::Kind;
    using UI::Moba::BarSlots::IsSide;
    using UI::Moba::BarSlots::Stored;
    using UI::Moba::BarSlots::SetStored;
    using UI::Moba::BarSlots::CanHoldItem;
    using UI::Moba::BarSlots::NUMBERED_COUNT;
    using UI::Moba::BarSlots::SLOT_COUNT;
    using UI::Moba::BarSlots::NO_SLOT;
    const Action old = BarActionAt(slot);
    if (old == action)
    {
        return true;
    }

    int emptySlot = NO_SLOT;
    if (old.kind == Kind::Ward || old.kind == Kind::Sweeper)
    {
        for (int i = 0; i < SLOT_COUNT && emptySlot == NO_SLOT; ++i)
        {
            if (i != slot && BarActionAt(i).kind == Kind::None)
            {
                emptySlot = i;
            }
        }
        if (emptySlot == NO_SLOT)
        {
            return false;
        }
    }

    if (action.kind == Kind::Skill)
    {
        for (int i = 0; i < SLOT_COUNT; ++i)
        {
            if (i != slot && BarActionAt(i) == action)
            {
                SetBarAction(i, Action());
            }
        }
    }

    SetBarAction(slot, action);
    if (emptySlot != NO_SLOT)
    {
        SetBarAction(emptySlot, old);
    }
    return true;
}

void SEASON3B::CNewUISkillList::UseBarSlot(int slot)
{
    if (BarActionAt(slot).kind == UI::Moba::BarSlots::Kind::Skill)
    {
        UseSkillIndex(BarSkillIndexAt(slot));
        return;
    }
    UI::Moba::BarSlots::Use(slot);
}

// A potion (or other item) carried on the cursor and dropped on a slot. Holding Shift makes it the automatic potion slot instead.
bool SEASON3B::CNewUISkillList::DropPickedItemOnBar(int slot)
{
    using UI::Moba::BarSlots::Action;
    using UI::Moba::BarSlots::Kind;
    using UI::Moba::BarSlots::IsSide;
    using UI::Moba::BarSlots::Stored;
    using UI::Moba::BarSlots::SetStored;
    using UI::Moba::BarSlots::CanHoldItem;
    using UI::Moba::BarSlots::NUMBERED_COUNT;
    using UI::Moba::BarSlots::SLOT_COUNT;
    using UI::Moba::BarSlots::NO_SLOT;
    SEASON3B::CNewUIPickedItem* picked = g_pPickedItem;
    const ITEM* item = (picked != NULL) ? picked->GetItem() : NULL;
    if (item == NULL || slot == NO_SLOT || !MouseLButtonPush)
    {
        return false;
    }

    MouseLButtonPush = false;   // one click is one drop

    if (CanHoldItem(item->Type))
    {
        const Action action = SEASON3B::IsRepeat(VK_SHIFT) ? Action{ Kind::AutoPotion, 0, 0 } : Action{ Kind::Item, (int)item->Type, (int)item->Level };
        if (PlaceOnBar(slot, action))
        {
            PlayBuffer(SOUND_CLICK01);
        }
    }

    // The item was only read, never moved: return it to its source slot.
    SEASON3B::CNewUIInventoryCtrl::BackupPickedItem();
    return true;
}

bool SEASON3B::CNewUISkillList::Update()
{
    if (g_MobaLevel > 0 && CharacterAttribute != nullptr)
    {
        s_mobaSkillBarMemory.Sync(m_iHotKeySkillType, CharacterAttribute->Skill);
    }

    EnsureMobaDefaultBar();
    UI::Moba::BarSlots::Update();
    DrinkAutoPotion();

    if (IsArrayIn(Hero->CurrentSkill) == true)
    {
        if (IsArrayUp(Hero->CurrentSkill) == true)
        {
            m_bHotKeySkillListUp = true;
        }
        else
        {
            m_bHotKeySkillListUp = false;
        }
    }

    if (Hero->m_pPet == NULL)
    {
        if (Hero->CurrentSkill >= AT_PET_COMMAND_DEFAULT && Hero->CurrentSkill < AT_PET_COMMAND_END)
        {
            Hero->CurrentSkill = 0;
        }
    }

    return true;
}

void SEASON3B::CNewUISkillList::EnsureMobaDefaultBar()
{
    if (g_MobaLevel <= 0 || CharacterAttribute == nullptr)
    {
        s_mobaBarFilled = false;
        return;
    }

    if (s_mobaBarFilled)
    {
        return;
    }

    for (int i = 1; i <= 9; ++i)
    {
        if (m_iHotKeySkillType[i] != -1)
        {
            s_mobaBarFilled = true; // player already has a bar set up
            return;
        }
    }

    // The skills of this match, in list order (the four attacks of the loadout come first, then the buffs and the summon).
    int owned[MAX_MAGIC];
    int ownedCount = 0;
    for (int j = 0; j < MAX_MAGIC; ++j)
    {
        const int t = CharacterAttribute->Skill[j];
        if (t <= 0 || (t >= AT_SKILL_STUN && t <= AT_SKILL_REMOVAL_BUFF))
        {
            continue;
        }

        const BYTE useType = SkillAttribute[t].SkillUseType;
        if (useType == SKILL_USE_TYPE_MASTER || useType == SKILL_USE_TYPE_MASTERLEVEL)
        {
            continue;
        }

        owned[ownedCount++] = j;
    }

    if (ownedCount == 0)
    {
        s_mobaBarFilled = false;   // the list is still on its way: it tries again
        return;
    }

    using UI::Moba::BarSlots::Action;
    using UI::Moba::BarSlots::Kind;
    using UI::Moba::BarSlots::NUMBERED_COUNT;
    using UI::Moba::BarSlots::SLOT_COUNT;
    using UI::Moba::BarSlots::Stored;
    using UI::Moba::BarSlots::SetStored;

    const auto onSideBar = [&](int skillNumber)
    {
        for (int slot = NUMBERED_COUNT; slot < SLOT_COUNT; ++slot)
        {
            const Action& stored = Stored(slot);
            if (stored.kind == Kind::Skill && stored.value == skillNumber)
            {
                return true;
            }
        }
        return false;
    };

    // MOBA preset: the first four attacks go to Q W E R (a slot the player already filled with something that works is left alone).
    if (UI::Moba::BarSlots::CurrentPreset() == UI::Moba::BarSlots::Preset::Moba)
    {
        for (int side = 0; side < MOBA_ATTACK_KEYS; ++side)
        {
            const int slot = NUMBERED_COUNT + side;
            const Action& stored = Stored(slot);
            const bool usable = stored.kind != Kind::None && !(stored.kind == Kind::Skill && GetSkillIndex(stored.value) == -1);
            if (usable)
            {
                continue;
            }

            for (int n = 0; n < ownedCount; ++n)
            {
                const int t = CharacterAttribute->Skill[owned[n]];
                const bool buff = t > 0 && t < MOBA_MAX_SKILL_NUMBER && g_MobaSkillIsBuff[t];
                if (!buff && !onSideBar(t))
                {
                    SetStored(slot, { Kind::Skill, t, 0 });
                    break;
                }
            }
        }
    }

    // The numbers take the rest, in order.
    int k = 1;
    for (int n = 0; n < ownedCount && k <= 9; ++n)
    {
        if (!onSideBar(CharacterAttribute->Skill[owned[n]]))
        {
            m_iHotKeySkillType[k++] = owned[n];
        }
    }

    s_mobaBarFilled = true;
}

void SEASON3B::CNewUISkillList::ResetMobaBarSkills()
{
    using UI::Moba::BarSlots::Action;
    using UI::Moba::BarSlots::Kind;
    using UI::Moba::BarSlots::NUMBERED_COUNT;
    using UI::Moba::BarSlots::SLOT_COUNT;
    using UI::Moba::BarSlots::Stored;
    using UI::Moba::BarSlots::SetStored;

    for (int i = 0; i <= NUMBERED_COUNT; ++i)
    {
        m_iHotKeySkillType[i] = -1;
    }
    s_mobaSkillBarMemory.Forget();
    for (int slot = NUMBERED_COUNT; slot < SLOT_COUNT; ++slot)
    {
        if (Stored(slot).kind == Kind::Skill)
        {
            SetStored(slot, Action());
        }
    }
    s_mobaBarFilled = false;
}


void SEASON3B::CNewUISkillList::RenderBarSkill(int iSkillIndex, float x, float y, float width, float height)
{
    const bool moba = (g_MobaLevel > 0);

    if (iSkillIndex >= AT_PET_COMMAND_DEFAULT && iSkillIndex < AT_PET_COMMAND_END)
    {
        if (Hero->m_pPet == NULL)
        {
            return;
        }
    }

    if (Hero->CurrentSkill == iSkillIndex)
    {
        SEASON3B::RenderImage(IMAGE_SKILLBOX_USE, x, y, width, height);
    }
    RenderSkillIcon(iSkillIndex, x + 6, y + 6, 20, 28);

    // Custom MOBA game mode: skill level badge + "+" on the bar slot.
    // iSkillIndex is an INDEX into CharacterAttribute->Skill[];
    // the real skill number is Skill[thatIndex].
    const int mobaIdx = iSkillIndex;
    const int mobaNum = (mobaIdx >= 0 && mobaIdx < MAX_MAGIC) ? (int)CharacterAttribute->Skill[mobaIdx] : 0;

    // Per-match cooldown sweep: darken the slot from the top down in proportion
    // to the time left, and show the remaining whole seconds. Only once the
    // post-cast grace window has elapsed - during it the skill is still castable.
    if (moba && mobaNum > 0 && mobaNum < MOBA_MAX_SKILL_NUMBER
        && g_MobaSkillCooldownEnd[mobaNum] > WorldTime
        && WorldTime >= g_MobaSkillCooldownGraceEnd[mobaNum])
    {
        const double remainMs = g_MobaSkillCooldownEnd[mobaNum] - WorldTime;
        const double fullMs = (g_MobaSkillCooldownFull[mobaNum] > 1.0)
            ? g_MobaSkillCooldownFull[mobaNum] : remainMs;
        float frac = (float)(remainMs / fullMs);
        if (frac < 0.f) frac = 0.f;
        if (frac > 1.f) frac = 1.f;

        const float innerH = height - 4.f;
        const float sweepH = innerH * frac;
        glColor4f(0.f, 0.f, 0.f, 0.62f);
        RenderColor(x + 2.f, y + 2.f + (innerH - sweepH), width - 4.f, sweepH);
        glColor3f(1.f, 1.f, 1.f);
        EndRenderColor();

        const int secs = (int)((remainMs / 1000.0) + 0.999);
        glColor3f(1.f, 1.f, 0.9f);
        SEASON3B::RenderNumber(x + width * 0.5f - 4.f, y + height * 0.5f - 5.f, secs);
        glColor3f(1.f, 1.f, 1.f);
    }
    if (moba && mobaNum > 0 && mobaNum < MOBA_MAX_SKILL_NUMBER && g_MobaHasSkill[mobaNum])
    {
        // Rank 0 = inactive until a point is put in it: the icon is darkened.
        if (g_MobaSkillLevel[mobaNum] == 0)
        {
            glColor4f(0.f, 0.f, 0.f, 0.68f);
            RenderColor(x + 2.f, y + 2.f, width - 4.f, height - 4.f);
            glColor3f(1.f, 1.f, 1.f);
            EndRenderColor();
        }

        glColor3f(1.f, 0.85f, 0.2f);
        SEASON3B::RenderNumber(x + 3.f, y + height - 13.f, (int)g_MobaSkillLevel[mobaNum]);
        glColor3f(1.f, 1.f, 1.f);

        if (MobaPointsFor(mobaNum) > 0 && g_MobaSkillLevel[mobaNum] < 5 && m_MobaBarPlusBoxCount < UI::Moba::BarSlots::SLOT_COUNT)
        {
            const float bx = x + width - 13.f;
            const float by = y - 1.f;
            glColor4f(0.f, 0.f, 0.f, 0.75f);
            RenderColor(bx - 1.f, by - 1.f, 14.f, 14.f);
            glColor3f(0.16f, 0.62f, 0.16f);
            RenderColor(bx, by, 12.f, 12.f);
            glColor3f(1.f, 1.f, 1.f);
            RenderColor(bx + 2.f, by + 5.f, 8.f, 2.f);
            RenderColor(bx + 5.f, by + 2.f, 2.f, 8.f);
            EndRenderColor();
            m_MobaBarPlusBox[m_MobaBarPlusBoxCount++] = { mobaNum, bx, by, 12.f, 12.f };
        }
    }
}

void SEASON3B::CNewUISkillList::RenderMobaSlot(int slot)
{
    const UI::Moba::BarSlots::Rect r = UI::Moba::BarSlots::SlotRect(slot);
    SEASON3B::RenderImage(IMAGE_SKILLBOX, r.x, r.y, r.width, r.height);

    switch (BarActionAt(slot).kind)
    {
    case UI::Moba::BarSlots::Kind::Skill:
        if (const int skillIndex = BarSkillIndexAt(slot); skillIndex != -1)
            RenderBarSkill(skillIndex, r.x, r.y, r.width, r.height);
        break;
    case UI::Moba::BarSlots::Kind::Ward:
    case UI::Moba::BarSlots::Kind::Sweeper:
        UI::Moba::BarSlots::RenderIcon(slot);
        break;
    default:
        if (UI::Moba::BarSlots::IsAutoDrinking(slot))
            SEASON3B::RenderImage(IMAGE_SKILLBOX_USE, r.x, r.y, r.width, r.height);
        break;
    }
}

// MOBA: the 18 slots of the action bar (keys 1-9 below, Q W E R T Y D F H above). The vanilla HUD frame only decorates 5 slots, so each one gets its own drawn
// frame; the strip that held the old potion count and the right-side command buttons is cleared first.
void SEASON3B::CNewUISkillList::RenderMobaBar()
{
    UI::Moba::BarSlots::RenderVitalBars();
    UI::Moba::BarSlots::RenderResourceBars();
    for (int slot = 0; slot < UI::Moba::BarSlots::SLOT_COUNT; ++slot)
    {
        RenderMobaSlot(slot);
    }
    UI::Moba::BarSlots::RenderKeys();
}

void SEASON3B::CNewUISkillList::RenderCurrentSkillAndHotSkillList()
{
    BYTE bySkillNumber = CharacterAttribute->SkillNumber;

    m_MobaBarPlusBoxCount = 0;

    if (bySkillNumber <= 0)
    {
        return;
    }

    if (g_MobaLevel > 0)
    {
        RenderMobaBar();
        return;
    }

    const int iStartSkillIndex = m_bHotKeySkillListUp ? 6 : 1;
    const float y = 431.f;
    const float width = 32.f;
    const float height = 38.f;
    const float baseX = 222.f;

    for (int i = 0; i < 5; ++i)
    {
        int iIndex = iStartSkillIndex + i;
        if (iIndex == 10)
        {
            iIndex = 0;
        }

        if (m_iHotKeySkillType[iIndex] != -1)
        {
            RenderBarSkill(m_iHotKeySkillType[iIndex], baseX + 32.f * i, y, width, height);
        }
    }

    RenderSkillIcon(Hero->CurrentSkill, 392.f, 437.f, 20.f, 28.f);
}

bool SEASON3B::CNewUISkillList::Render()
{
    int i;
    float x, y, width, height;

    BYTE bySkillNumber = CharacterAttribute->SkillNumber;

    m_MobaPlusBoxCount = 0;

    if (bySkillNumber > 0)
    {
        if (m_bSkillList == true)
        {
            x = 385; y = (g_MobaLevel > 0) ? (MOBA_WINDOW_BASE_Y - CMobaPetHud::ReservedHeight()) : 390.f;   width = 32; height = 38;
            const float mobaBaseY = y;
            float fOrigX = 385.f;
            int iSkillType = 0;
            int iSkillCount = 0;

            for (i = 0; i < MAX_MAGIC; ++i)
            {
                iSkillType = CharacterAttribute->Skill[i];

                if (iSkillType != 0 && (iSkillType < AT_SKILL_STUN || iSkillType > AT_SKILL_REMOVAL_BUFF))
                {
                    BYTE bySkillUseType = SkillAttribute[iSkillType].SkillUseType;

                    if (bySkillUseType == SKILL_USE_TYPE_MASTER || bySkillUseType == SKILL_USE_TYPE_MASTERLEVEL)
                    {
                        continue;
                    }

                    if (iSkillCount == 18)
                    {
                        y -= height;
                    }

                    if (iSkillCount < 14)
                    {
                        int iRemainder = iSkillCount % 2;
                        int iQuotient = iSkillCount / 2;

                        if (iRemainder == 0)
                        {
                            x = fOrigX + iQuotient * width;
                        }
                        else
                        {
                            x = fOrigX - (iQuotient + 1) * width;
                        }
                    }
                    else if (iSkillCount >= 14 && iSkillCount < 18)
                    {
                        x = fOrigX - (8 * width) - ((iSkillCount - 14) * width);
                    }
                    else
                    {
                        x = fOrigX - (12 * width) + ((iSkillCount - 17) * width);
                    }

                    if (g_MobaLevel > 0)
                    {
                        x = MOBA_WINDOW_X + (iSkillCount % MOBA_WINDOW_COLUMNS) * MOBA_WINDOW_STEP_X;
                        y = mobaBaseY - (iSkillCount / MOBA_WINDOW_COLUMNS) * height;
                    }

                    iSkillCount++;

                    if (i == Hero->CurrentSkill)
                    {
                        SEASON3B::RenderImage(IMAGE_SKILLBOX_USE, x, y, width, height);
                    }
                    else
                    {
                        SEASON3B::RenderImage(IMAGE_SKILLBOX, x, y, width, height);
                    }

                    RenderSkillIcon(i, x + 6, y + 6, 20, 28);

                    // Custom MOBA game mode: current skill level badge (bottom-left); rank 0 = inactive (darkened).
                    if (g_MobaLevel > 0 && iSkillType > 0 && iSkillType < MOBA_MAX_SKILL_NUMBER
                        && g_MobaHasSkill[iSkillType])
                    {
                        if (g_MobaSkillLevel[iSkillType] == 0)
                        {
                            glColor4f(0.f, 0.f, 0.f, 0.68f);
                            RenderColor(x + 2.f, y + 2.f, width - 4.f, height - 4.f);
                            glColor3f(1.f, 1.f, 1.f);
                            EndRenderColor();
                        }

                        glColor3f(1.f, 0.85f, 0.2f);
                        SEASON3B::RenderNumber(x + 3.f, y + height - 13.f, (int)g_MobaSkillLevel[iSkillType]);
                        glColor3f(1.f, 1.f, 1.f);
                    }

                    // Custom MOBA game mode: "+" box to spend a champion skill point.
                    if (g_MobaLevel > 0 && MobaPointsFor(iSkillType) > 0
                        && iSkillType > 0 && iSkillType < MOBA_MAX_SKILL_NUMBER
                        && g_MobaHasSkill[iSkillType] && g_MobaSkillLevel[iSkillType] < 5
                        && m_MobaPlusBoxCount < 32)
                    {
                        const float bx = x + width - 13.f;
                        const float by = y - 1.f;
                        glColor4f(0.f, 0.f, 0.f, 0.75f);
                        RenderColor(bx - 1.f, by - 1.f, 14.f, 14.f);
                        glColor3f(0.16f, 0.62f, 0.16f);
                        RenderColor(bx, by, 12.f, 12.f);
                        glColor3f(1.f, 1.f, 1.f);
                        RenderColor(bx + 2.f, by + 5.f, 8.f, 2.f);
                        RenderColor(bx + 5.f, by + 2.f, 2.f, 8.f);
                        EndRenderColor();
                        m_MobaPlusBox[m_MobaPlusBoxCount++] = { iSkillType, bx, by, 12.f, 12.f };
                    }
                }
            }
            RenderPetSkill();
        }
    }

    // Do NOT reset m_bRenderSkillInfo here. UpdateMouseEvent() runs once per fixed 50Hz tick and is
    // the sole authority on hover state (it re-derives true/false fresh every tick), but Render()
    // runs at full render rate (~120fps+, decoupled from the tick since the fixed-timestep refactor
    // -- see SceneManager.cpp's UpdateSceneState()). Clearing the flag here was a one-shot
    // consume-and-reset that only rendered the tooltip on the first render frame after each tick,
    // then skipped it for the remaining ~1-2 render frames until the next tick fired -- a rapid
    // strobe, reported as the tooltip "rapidly blinking" while hovering. Safe to just read it every
    // frame instead: CNewUI3DCamera::Render() already drains m_deque2DEffects fully every single
    // call (NewUI3DRenderMng.cpp), so re-queuing every render frame while still hovering does not
    // accumulate or leak.
    if (m_bRenderSkillInfo == true && m_pNewUI3DRenderMng)
    {
        m_pNewUI3DRenderMng->RenderUI2DEffect(INVENTORY_CAMERA_Z_ORDER, UI2DEffectCallback, this, 0, 0);
    }

    return true;
}

void SEASON3B::CNewUISkillList::RenderSkillInfo()
{
    UI::Skills::Tooltip::Render(m_iRenderSkillInfoPosX + 15, m_iRenderSkillInfoPosY - 10, m_iRenderSkillInfoType);
}

float SEASON3B::CNewUISkillList::GetLayerDepth()
{
    return 5.2f;
}

WORD SEASON3B::CNewUISkillList::GetHeroPriorSkill()
{
    return m_wHeroPriorSkill;
}

void SEASON3B::CNewUISkillList::SetHeroPriorSkill(BYTE bySkill)
{
    m_wHeroPriorSkill = bySkill;
}

void SEASON3B::CNewUISkillList::RenderPetSkill()
{
    if (Hero->m_pPet == NULL)
    {
        return;
    }

    float x, y, width, height;

    x = 353.f; y = 352; width = 32; height = 38;
    for (int i = AT_PET_COMMAND_DEFAULT; i < AT_PET_COMMAND_END; ++i)
    {
        if (i == Hero->CurrentSkill)
        {
            SEASON3B::RenderImage(IMAGE_SKILLBOX_USE, x, y, width, height);
        }
        else
        {
            SEASON3B::RenderImage(IMAGE_SKILLBOX, x, y, width, height);
        }

        RenderSkillIcon(i, x + 6, y + 6, 20, 28);
        x += width;
    }
}

void SEASON3B::CNewUISkillList::RenderSkillIcon(int iIndex, float x, float y, float width, float height)
{
    auto bySkillType = CharacterAttribute->Skill[iIndex];

    if (bySkillType == 0)
    {
        return;
    }

    if (iIndex >= AT_PET_COMMAND_DEFAULT)
    {
        bySkillType = (ActionSkillType)iIndex;
    }

    bool bCantSkill = false;

    BYTE bySkillUseType = SkillAttribute[bySkillType].SkillUseType;
    int Skill_Icon = SkillAttribute[bySkillType].Magic_Icon;

    if (!gSkillManager.AreSkillAttributeRequirementsMet(bySkillType))
    {
        bCantSkill = true;
    }

    if (IsCanBCSkill(bySkillType) == false)
    {
        bCantSkill = true;
    }
    if (g_isCharacterBuff((&Hero->Object), eBuff_AddSkill) && bySkillUseType == SKILL_USE_TYPE_BRAND)
    {
        bCantSkill = true;
    }
    auto isSittingOnPet = (Hero->Helper.Type == MODEL_HORN_OF_UNIRIA || Hero->Helper.Type == MODEL_HORN_OF_DINORANT || Hero->Helper.Type == MODEL_HORN_OF_FENRIR);
    if (bySkillType == AT_SKILL_IMPALE && !isSittingOnPet)
    {
        bCantSkill = true;
    }

    if (bySkillType == AT_SKILL_IMPALE && isSittingOnPet)
    {
        int iTypeL = CharacterMachine->Equipment[EQUIPMENT_WEAPON_LEFT].Type;
        int iTypeR = CharacterMachine->Equipment[EQUIPMENT_WEAPON_RIGHT].Type;
        if ((iTypeL < ITEM_SPEAR || iTypeL >= ITEM_BOW) && (iTypeR < ITEM_SPEAR || iTypeR >= ITEM_BOW))
        {
            bCantSkill = true;
        }
    }

    if (isSittingOnPet
        && ((bySkillType >= AT_SKILL_BLOCKING && bySkillType <= AT_SKILL_SLASH)
            || bySkillType == AT_SKILL_FALLING_SLASH_STR
            || bySkillType == AT_SKILL_LUNGE_STR
            || bySkillType == AT_SKILL_CYCLONE_STR
            || bySkillType == AT_SKILL_CYCLONE_STR_MG
            || bySkillType == AT_SKILL_SLASH_STR
            ))
    {
        bCantSkill = true;
    }

    if ((bySkillType == AT_SKILL_POWER_SLASH || bySkillType == AT_SKILL_POWER_SLASH_STR)
        && isSittingOnPet)
    {
        bCantSkill = true;
    }

    if (bySkillType == AT_SKILL_PARTY_TELEPORT && PartyNumber <= 0)
    {
        bCantSkill = true;
    }

    if (bySkillType == AT_SKILL_PARTY_TELEPORT && (IsDoppelGanger1() || IsDoppelGanger2() || IsDoppelGanger3() || IsDoppelGanger4()))
    {
        bCantSkill = true;
    }

    if (bySkillType == AT_SKILL_EARTHSHAKE || bySkillType == AT_SKILL_EARTHSHAKE_STR || bySkillType == AT_SKILL_EARTHSHAKE_MASTERY)
    {
        BYTE byDarkHorseLife = 0;
        byDarkHorseLife = CharacterMachine->Equipment[EQUIPMENT_HELPER].Durability;
        if (byDarkHorseLife == 0 || Hero->Helper.Type != MODEL_DARK_HORSE_ITEM)
        {
            bCantSkill = true;
        }
    }
#ifdef PJH_FIX_SPRIT
    /*박종훈*/
    if (bySkillType >= AT_PET_COMMAND_DEFAULT && bySkillType < AT_PET_COMMAND_END)
    {
        int iCharisma = CharacterAttribute->Charisma + CharacterAttribute->AddCharisma;
        PET_INFO PetInfo;
        giPetManager::GetPetInfo(PetInfo, 421 - PET_TYPE_DARK_SPIRIT);
        int RequireCharisma = (185 + (PetInfo.m_wLevel * 15));
        if (RequireCharisma > iCharisma)
        {
            bCantSkill = true;
        }
    }
#endif //PJH_FIX_SPRIT
    if ((bySkillType == AT_SKILL_INFINITY_ARROW)
        || (bySkillType == AT_SKILL_INFINITY_ARROW_STR)
        || (bySkillType == AT_SKILL_EXPANSION_OF_WIZARDRY)
        || (bySkillType == AT_SKILL_EXPANSION_OF_WIZARDRY_STR)
        || (bySkillType == AT_SKILL_EXPANSION_OF_WIZARDRY_MASTERY)
        )
    {
        if ((g_isCharacterBuff((&Hero->Object), eBuff_InfinityArrow)) || (g_isCharacterBuff((&Hero->Object), eBuff_SwellOfMagicPower)))
        {
            bCantSkill = true;
        }
    }

    if (bySkillType == AT_SKILL_FIRE_SLASH || bySkillType == AT_SKILL_FIRE_SLASH_STR)
    {
        int Strength;
        const WORD wRequireStrength = 596;
        Strength = CharacterAttribute->Strength + CharacterAttribute->AddStrength;
        if (Strength < wRequireStrength)
        {
            bCantSkill = true;
        }
        int iTypeL = CharacterMachine->Equipment[EQUIPMENT_WEAPON_LEFT].Type;
        int iTypeR = CharacterMachine->Equipment[EQUIPMENT_WEAPON_RIGHT].Type;

        if (!(iTypeR != -1 && (iTypeR < ITEM_STAFF || iTypeR >= ITEM_STAFF + MAX_ITEM_INDEX) && (iTypeL < ITEM_STAFF || iTypeL >= ITEM_STAFF + MAX_ITEM_INDEX)))
        {
            bCantSkill = true;
        }
    }

    switch (bySkillType)
    {
        //case AT_SKILL_PIERCING:
    case AT_SKILL_ICE_ARROW:
    case AT_SKILL_ICE_ARROW_STR:
    {
        int  Dexterity;
        const WORD wRequireDexterity = 646;
        Dexterity = CharacterAttribute->Dexterity + CharacterAttribute->AddDexterity;
        if (Dexterity < wRequireDexterity)
        {
            bCantSkill = true;
        }
    }break;
    }

    if (bySkillType == AT_SKILL_TWISTING_SLASH
        || bySkillType == AT_SKILL_TWISTING_SLASH_STR
        || bySkillType == AT_SKILL_TWISTING_SLASH_STR_MG
        || bySkillType == AT_SKILL_TWISTING_SLASH_MASTERY
        || bySkillType == AT_SKILL_RAGEFUL_BLOW
        || bySkillType == AT_SKILL_RAGEFUL_BLOW_STR
        || bySkillType == AT_SKILL_RAGEFUL_BLOW_MASTERY
        || bySkillType == AT_SKILL_DEATHSTAB
        || bySkillType == AT_SKILL_DEATHSTAB_STR
        )
    {
        int iTypeL = CharacterMachine->Equipment[EQUIPMENT_WEAPON_LEFT].Type;
        int iTypeR = CharacterMachine->Equipment[EQUIPMENT_WEAPON_RIGHT].Type;

        if (!(iTypeR != -1 && (iTypeR < ITEM_STAFF || iTypeR >= ITEM_STAFF + MAX_ITEM_INDEX) && (iTypeL < ITEM_STAFF || iTypeL >= ITEM_STAFF + MAX_ITEM_INDEX)))
        {
            bCantSkill = true;
        }
    }

    if (gMapManager.InChaosCastle() == true)
    {
        if (bySkillType == AT_SKILL_EARTHSHAKE
            || bySkillType == AT_SKILL_EARTHSHAKE_STR
            || bySkillType == AT_SKILL_EARTHSHAKE_MASTERY
            || bySkillType == AT_SKILL_RIDER
            || (static_cast<int>(bySkillType) >= static_cast<int>(AT_PET_COMMAND_DEFAULT) && static_cast<int>(bySkillType) <= static_cast<int>(AT_PET_COMMAND_TARGET))
            )
        {
            bCantSkill = true;
        }
    }
    else
    {
        if (bySkillType == AT_SKILL_EARTHSHAKE
            || bySkillType == AT_SKILL_EARTHSHAKE_STR
            || bySkillType == AT_SKILL_EARTHSHAKE_MASTERY)
        {
            BYTE byDarkHorseLife = 0;
            byDarkHorseLife = CharacterMachine->Equipment[EQUIPMENT_HELPER].Durability;
            if (byDarkHorseLife == 0)
            {
                bCantSkill = true;
            }
        }
    }

    if (!g_CMonkSystem.IsSwordformGlovesUseSkill(bySkillType))
    {
        bCantSkill = true;
    }
    if (g_CMonkSystem.IsRideNotUseSkill(bySkillType, Hero->Helper.Type))
    {
        bCantSkill = true;
    }

    ITEM* pLeftRing = &CharacterMachine->Equipment[EQUIPMENT_RING_LEFT];
    ITEM* pRightRing = &CharacterMachine->Equipment[EQUIPMENT_RING_RIGHT];

    if (g_CMonkSystem.IsChangeringNotUseSkill(pLeftRing->Type, pRightRing->Type, pLeftRing->Level, pRightRing->Level)
        && (gCharacterManager.GetBaseClass(Hero->Class) == CLASS_RAGEFIGHTER))
    {
        bCantSkill = true;
    }

    float fU, fV;
    int iKindofSkill = 0;

    if (!g_csItemOption.IsNonWeaponSkillOrIsSkillEquipped(bySkillType))
    {
        bCantSkill = true;
    }

    // Custom MOBA game mode: a champion can always use its loadout skills. The flat clone
    // stats and the basic starter weapon fail the client-side stat / weapon checks above,
    // but the server allows the cast, so don't grey the icon.
    if (g_MobaLevel > 0)
    {
        bCantSkill = false;
    }

    if (static_cast<int>(bySkillType) >= static_cast<int>(AT_PET_COMMAND_DEFAULT) && static_cast<int>(bySkillType) <= static_cast<int>(AT_PET_COMMAND_END))
    {
        fU = ((static_cast<int>(bySkillType) - AT_PET_COMMAND_DEFAULT) % 8) * width / 256.f;
        fV = ((static_cast<int>(bySkillType) - AT_PET_COMMAND_DEFAULT) / 8) * height / 256.f;
        iKindofSkill = KOS_COMMAND;
    }
    else if (bySkillType == AT_SKILL_PLASMA_STORM_FENRIR)
    {
        fU = 4 * width / 256.f;
        fV = 0.f;
        iKindofSkill = KOS_COMMAND;
    }
    else if ((bySkillType >= AT_SKILL_ALICE_DRAINLIFE && bySkillType <= AT_SKILL_ALICE_THORNS))
    {
        fU = ((bySkillType - AT_SKILL_ALICE_DRAINLIFE) % 8) * width / 256.f;
        fV = 3 * height / 256.f;
        iKindofSkill = KOS_SKILL2;
    }
    else if (bySkillType >= AT_SKILL_ALICE_SLEEP && bySkillType <= AT_SKILL_ALICE_BLIND)
    {
        fU = ((bySkillType - AT_SKILL_ALICE_SLEEP + 4) % 8) * width / 256.f;
        fV = 3 * height / 256.f;
        iKindofSkill = KOS_SKILL2;
    }
    else if (bySkillType == AT_SKILL_ALICE_BERSERKER)
    {
        fU = 10 * width / 256.f;
        fV = 3 * height / 256.f;
        iKindofSkill = KOS_SKILL2;
    }
    else if (bySkillType >= AT_SKILL_ALICE_WEAKNESS && bySkillType <= AT_SKILL_ALICE_ENERVATION)
    {
        fU = (bySkillType - AT_SKILL_ALICE_WEAKNESS + 8) * width / 256.f;
        fV = 3 * height / 256.f;
        iKindofSkill = KOS_SKILL2;
    }
    else if (bySkillType >= AT_SKILL_SUMMON_EXPLOSION && bySkillType <= AT_SKILL_SUMMON_REQUIEM)
    {
        fU = ((bySkillType - AT_SKILL_SUMMON_EXPLOSION + 6) % 8) * width / 256.f;
        fV = 3 * height / 256.f;
        iKindofSkill = KOS_SKILL2;
    }
    else if (bySkillType == AT_SKILL_SUMMON_POLLUTION)
    {
        fU = 11 * width / 256.f;
        fV = 3 * height / 256.f;
        iKindofSkill = KOS_SKILL2;
    }
    else if (bySkillType == AT_SKILL_STRIKE_OF_DESTRUCTION)
    {
        fU = 7 * width / 256.f;
        fV = 2 * height / 256.f;
        iKindofSkill = KOS_SKILL2;
    }
    else if (bySkillType == AT_SKILL_CHAOTIC_DISEIER)
    {
        fU = 3 * width / 256.f;
        fV = 8 * height / 256.f;
        iKindofSkill = KOS_SKILL2;
    }
    else if (bySkillType == AT_SKILL_RECOVER)
    {
        fU = 9 * width / 256.f;
        fV = 2 * height / 256.f;
        iKindofSkill = KOS_SKILL2;
    }
    else if (bySkillType == AT_SKILL_MULTI_SHOT)
    {
        if (gCharacterManager.GetEquipedBowType_Skill() == BOWTYPE_NONE)
        {
            bCantSkill = true;
        }

        fU = 0 * width / 256.f;
        fV = 8 * height / 256.f;
        iKindofSkill = KOS_SKILL2;
    }
    else if (bySkillType == AT_SKILL_FLAME_STRIKE)
    {
        int iTypeL = CharacterMachine->Equipment[EQUIPMENT_WEAPON_LEFT].Type;
        int iTypeR = CharacterMachine->Equipment[EQUIPMENT_WEAPON_RIGHT].Type;

        if (!(iTypeR != -1 && (iTypeR < ITEM_STAFF || iTypeR >= ITEM_STAFF + MAX_ITEM_INDEX) && (iTypeL < ITEM_STAFF || iTypeL >= ITEM_STAFF + MAX_ITEM_INDEX)))
        {
            bCantSkill = true;
        }

        fU = 1 * width / 256.f;
        fV = 8 * height / 256.f;
        iKindofSkill = KOS_SKILL2;
    }
    else if (bySkillType == AT_SKILL_GIGANTIC_STORM)
    {
        fU = 2 * width / 256.f;
        fV = 8 * height / 256.f;
        iKindofSkill = KOS_SKILL2;
    }
    else if (bySkillType == AT_SKILL_LIGHTNING_SHOCK)
    {
        fU = 2 * width / 256.f;
        fV = 3 * height / 256.f;
        iKindofSkill = KOS_SKILL2;
    }
    else if (bySkillType == AT_SKILL_EXPANSION_OF_WIZARDRY)
    {
        fU = 8 * width / 256.f;
        fV = 2 * height / 256.f;
        iKindofSkill = KOS_SKILL2;
    }
    else if (bySkillUseType == 4)
    {
        fU = (width / 256.f) * (Skill_Icon % 12);
        fV = (height / 256.f) * ((Skill_Icon / 12) + 4);
        iKindofSkill = KOS_SKILL2;
    }
    else if (bySkillType >= AT_SKILL_KILLING_BLOW)
    {
        fU = ((bySkillType - AT_SKILL_KILLING_BLOW) % 12) * width / 256.f;
        fV = ((bySkillType - AT_SKILL_KILLING_BLOW) / 12) * height / 256.f;
        iKindofSkill = KOS_SKILL3;
    }
    else if (bySkillType >= AT_SKILL_SPIRAL_SLASH)
    {
        fU = ((bySkillType - AT_SKILL_SPIRAL_SLASH) % 8) * width / 256.f;
        fV = ((bySkillType - AT_SKILL_SPIRAL_SLASH) / 8) * height / 256.f;
        iKindofSkill = KOS_SKILL2;
    }
    else
    {
        fU = ((bySkillType - 1) % 8) * width / 256.f;
        fV = ((bySkillType - 1) / 8) * height / 256.f;
        iKindofSkill = KOS_SKILL1;
    }
    int iSkillIndex = 0;
    switch (iKindofSkill)
    {
    case KOS_COMMAND:
    {
        iSkillIndex = IMAGE_COMMAND;
    }break;
    case KOS_SKILL1:
    {
        iSkillIndex = IMAGE_SKILL1;
    }break;
    case KOS_SKILL2:
    {
        iSkillIndex = IMAGE_SKILL2;
    }break;
    case KOS_SKILL3:
    {
        iSkillIndex = IMAGE_SKILL3;
    }break;
    }

    if (bySkillType >= AT_SKILL_MASTER_BEGIN)
    {
        if (bCantSkill)
        {
            RenderImage(BITMAP_INTERFACE_MASTER_BEGIN + 3, x, y, width, height, (20.f / 512.f) * (Skill_Icon % 25), ((28.f / 512.f) * ((Skill_Icon / 25))), 20.f / 512.f, 28.f / 512.f);
        }
        else
        {
            RenderImage(BITMAP_INTERFACE_MASTER_BEGIN + 2, x, y, width, height, (20.f / 512.f)* (Skill_Icon % 25), ((28.f / 512.f)* ((Skill_Icon / 25))), 20.f / 512.f, 28.f / 512.f);
        }
    }
    else
    {
        if (bCantSkill == true)
        {
            iSkillIndex += 6;
        }

        if (iSkillIndex != 0)
        {
            RenderBitmap(iSkillIndex, x, y, width, height, fU, fV, width / 256.f, height / 256.f);
        }
    }

    int iHotKey = -1;
    for (int i = 0; i < SKILLHOTKEY_COUNT; ++i)
    {
        if (m_iHotKeySkillType[i] == iIndex)
        {
            iHotKey = i;
            break;
        }
    }

    if (iHotKey != -1)
    {
        glColor3f(1.f, 0.9f, 0.8f);
        SEASON3B::RenderNumber(x + 20, y + 20, iHotKey);
        glColor3f(1.f, 1.f, 1.f);
    }

    if ((bySkillType == AT_SKILL_CHAIN_DRIVE
        || bySkillType == AT_SKILL_CHAIN_DRIVE_STR
        || bySkillType == AT_SKILL_DRAGON_KICK
        || bySkillType == AT_SKILL_DRAGON_ROAR
        || bySkillType == AT_SKILL_DRAGON_ROAR_STR) && (bCantSkill))
        return;

    if ((bySkillType != AT_SKILL_INFINITY_ARROW)
        && (bySkillType != AT_SKILL_INFINITY_ARROW_STR)
        && (bySkillType != AT_SKILL_EXPANSION_OF_WIZARDRY)
        && (bySkillType != AT_SKILL_EXPANSION_OF_WIZARDRY_STR)
        && (bySkillType != AT_SKILL_EXPANSION_OF_WIZARDRY_MASTERY)
        )
    {
        RenderSkillDelay(iIndex, x, y, width, height);
    }
}

void SEASON3B::CNewUISkillList::RenderSkillDelay(int iIndex, float x, float y, float width, float height)
{
    int iSkillDelay = CharacterAttribute->SkillDelay[iIndex];
    if (iSkillDelay > 0)
    {
        int iSkillType = CharacterAttribute->Skill[iIndex];

        if (iSkillType == AT_SKILL_PLASMA_STORM_FENRIR)
        {
            if (!CheckAttack())
            {
                return;
            }
        }

        int iSkillMaxDelay = SkillAttribute[iSkillType].Delay;

        auto fPersent = (float)(iSkillDelay / (float)iSkillMaxDelay);

        EnableAlphaTest();
        glColor4f(1.f, 0.5f, 0.5f, 0.5f);
        float fdeltaH = height * fPersent;
        RenderColor(x, y + height - fdeltaH, width, fdeltaH);
        EndRenderColor();
    }
}

bool SEASON3B::CNewUISkillList::IsSkillListUp()
{
    return m_bHotKeySkillListUp;
}

void SEASON3B::CNewUISkillList::ResetMouseLButton()
{
    MouseLButton = false;
    MouseLButtonPop = false;
    MouseLButtonPush = false;
}

void SEASON3B::CNewUISkillList::UI2DEffectCallback(LPVOID pClass, DWORD dwParamA, DWORD dwParamB)
{
    if (pClass)
    {
        auto* pSkillList = (CNewUISkillList*)(pClass);
        pSkillList->RenderSkillInfo();
    }
}

void SEASON3B::CNewUIMainFrameWindow::SetPreExp_Wide(__int64 dwPreExp)
{
    m_loPreExp = dwPreExp;
}

void SEASON3B::CNewUIMainFrameWindow::SetGetExp_Wide(__int64 dwGetExp)
{
    m_loGetExp = dwGetExp;

    if (m_loGetExp > 0)
    {
        m_bExpEffect = true;
        m_dwExpEffectTime = timeGetTime();
    }
}

void SEASON3B::CNewUIMainFrameWindow::SetPreExp(__int64 dwPreExp)
{
    m_dwPreExp = dwPreExp;
}

void SEASON3B::CNewUIMainFrameWindow::SetGetExp(__int64 dwGetExp)
{
    m_dwGetExp = dwGetExp;

    if (m_dwGetExp > 0)
    {
        m_bExpEffect = true;
        m_dwExpEffectTime = timeGetTime();
    }
}

void SEASON3B::CNewUIMainFrameWindow::SetBtnState(int iBtnType, bool bStateDown)
{
    switch (iBtnType)
    {
#ifdef PBG_ADD_INGAMESHOP_UI_MAINFRAME
    case MAINFRAME_BTN_PARTCHARGE:
    {
        if (bStateDown)
        {
            m_BtnCShop.UnRegisterButtonState();
            m_BtnCShop.RegisterButtonState(BUTTON_STATE_UP, IMAGE_MENU_BTN_CSHOP, 2);
            m_BtnCShop.RegisterButtonState(BUTTON_STATE_OVER, IMAGE_MENU_BTN_CSHOP, 3);
            m_BtnCShop.RegisterButtonState(BUTTON_STATE_DOWN, IMAGE_MENU_BTN_CSHOP, 2);
            m_BtnCShop.ChangeImgIndex(IMAGE_MENU_BTN_CSHOP, 2);
        }
        else
        {
            m_BtnCShop.UnRegisterButtonState();
            m_BtnCShop.RegisterButtonState(BUTTON_STATE_UP, IMAGE_MENU_BTN_CSHOP, 0);
            m_BtnCShop.RegisterButtonState(BUTTON_STATE_OVER, IMAGE_MENU_BTN_CSHOP, 1);
            m_BtnCShop.RegisterButtonState(BUTTON_STATE_DOWN, IMAGE_MENU_BTN_CSHOP, 2);
            m_BtnCShop.ChangeImgIndex(IMAGE_MENU_BTN_CSHOP, 0);
        }
    }
    break;
#endif //defined defined PBG_ADD_INGAMESHOP_UI_MAINFRAME
    case MAINFRAME_BTN_CHAINFO:
    {
        if (bStateDown)
        {
            m_BtnChaInfo.UnRegisterButtonState();
            m_BtnChaInfo.RegisterButtonState(BUTTON_STATE_UP, IMAGE_MENU_BTN_CHAINFO, 2);
            m_BtnChaInfo.RegisterButtonState(BUTTON_STATE_OVER, IMAGE_MENU_BTN_CHAINFO, 3);
            m_BtnChaInfo.RegisterButtonState(BUTTON_STATE_DOWN, IMAGE_MENU_BTN_CHAINFO, 2);
            m_BtnChaInfo.ChangeImgIndex(IMAGE_MENU_BTN_CHAINFO, 2);
        }
        else
        {
            m_BtnChaInfo.UnRegisterButtonState();
            m_BtnChaInfo.RegisterButtonState(BUTTON_STATE_UP, IMAGE_MENU_BTN_CHAINFO, 0);
            m_BtnChaInfo.RegisterButtonState(BUTTON_STATE_OVER, IMAGE_MENU_BTN_CHAINFO, 1);
            m_BtnChaInfo.RegisterButtonState(BUTTON_STATE_DOWN, IMAGE_MENU_BTN_CHAINFO, 2);
            m_BtnChaInfo.ChangeImgIndex(IMAGE_MENU_BTN_CHAINFO, 0);
        }
    }
    break;
    case MAINFRAME_BTN_MYINVEN:
    {
        if (bStateDown)
        {
            m_BtnMyInven.UnRegisterButtonState();
            m_BtnMyInven.RegisterButtonState(BUTTON_STATE_UP, IMAGE_MENU_BTN_MYINVEN, 2);
            m_BtnMyInven.RegisterButtonState(BUTTON_STATE_OVER, IMAGE_MENU_BTN_MYINVEN, 3);
            m_BtnMyInven.RegisterButtonState(BUTTON_STATE_DOWN, IMAGE_MENU_BTN_MYINVEN, 2);
            m_BtnMyInven.ChangeImgIndex(IMAGE_MENU_BTN_MYINVEN, 2);
        }
        else
        {
            m_BtnMyInven.UnRegisterButtonState();
            m_BtnMyInven.RegisterButtonState(BUTTON_STATE_UP, IMAGE_MENU_BTN_MYINVEN, 0);
            m_BtnMyInven.RegisterButtonState(BUTTON_STATE_OVER, IMAGE_MENU_BTN_MYINVEN, 1);
            m_BtnMyInven.RegisterButtonState(BUTTON_STATE_DOWN, IMAGE_MENU_BTN_MYINVEN, 2);
            m_BtnMyInven.ChangeImgIndex(IMAGE_MENU_BTN_MYINVEN, 0);
        }
    }
    break;
    case MAINFRAME_BTN_FRIEND:
    {
        if (bStateDown)
        {
            m_BtnFriend.UnRegisterButtonState();
            m_BtnFriend.RegisterButtonState(BUTTON_STATE_UP, IMAGE_MENU_BTN_FRIEND, 2);
            m_BtnFriend.RegisterButtonState(BUTTON_STATE_OVER, IMAGE_MENU_BTN_FRIEND, 3);
            m_BtnFriend.RegisterButtonState(BUTTON_STATE_DOWN, IMAGE_MENU_BTN_FRIEND, 2);
            m_BtnFriend.ChangeImgIndex(IMAGE_MENU_BTN_FRIEND, 2);
        }
        else
        {
            m_BtnFriend.UnRegisterButtonState();
            m_BtnFriend.RegisterButtonState(BUTTON_STATE_UP, IMAGE_MENU_BTN_FRIEND, 0);
            m_BtnFriend.RegisterButtonState(BUTTON_STATE_OVER, IMAGE_MENU_BTN_FRIEND, 1);
            m_BtnFriend.RegisterButtonState(BUTTON_STATE_DOWN, IMAGE_MENU_BTN_FRIEND, 2);
            m_BtnFriend.ChangeImgIndex(IMAGE_MENU_BTN_FRIEND, 0);
        }
    }
    break;
    case MAINFRAME_BTN_WINDOW:
    {
        if (bStateDown)
        {
            m_BtnWindow.UnRegisterButtonState();
            m_BtnWindow.RegisterButtonState(BUTTON_STATE_UP, IMAGE_MENU_BTN_WINDOW, 2);
            m_BtnWindow.RegisterButtonState(BUTTON_STATE_OVER, IMAGE_MENU_BTN_WINDOW, 3);
            m_BtnWindow.RegisterButtonState(BUTTON_STATE_DOWN, IMAGE_MENU_BTN_WINDOW, 2);
            m_BtnWindow.ChangeImgIndex(IMAGE_MENU_BTN_WINDOW, 2);
        }
        else
        {
            m_BtnWindow.UnRegisterButtonState();
            m_BtnWindow.RegisterButtonState(BUTTON_STATE_UP, IMAGE_MENU_BTN_WINDOW, 0);
            m_BtnWindow.RegisterButtonState(BUTTON_STATE_OVER, IMAGE_MENU_BTN_WINDOW, 1);
            m_BtnWindow.RegisterButtonState(BUTTON_STATE_DOWN, IMAGE_MENU_BTN_WINDOW, 2);
            m_BtnWindow.ChangeImgIndex(IMAGE_MENU_BTN_WINDOW, 0);
        }
    }
    break;
    }
}
