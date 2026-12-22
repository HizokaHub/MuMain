#include "stdafx.h"
#include "UI/NewUI/NewUIManager.h"
#include "UI/NewUI/NewUISystem.h"        // g_pNewUIMiniMap (corner-minimap interleave)
#include "UI/NewUI/HUD/NewUIMiniMap.h"
#include "UI/Legacy/UIControls.h"  // CUITextInputBox::GetFocusedPortable (issue #447)
#include "World/Moba/MobaBanner.h"
#include "World/MuNormal/BossBanner.h"
#include "World/MuNormal/BossVault.h"
#include "World/Moba/MobaCommander.h"   // RtsView
#include "UI/NewUI/NPCs/MobaShopPanel.h" // Active: the message windows go behind the open shop


using namespace SEASON3B;

namespace
{
    // The commander's RTS view (commanders mode) takes the hero HUD away: the main bar with its orbs and potion slots, the skill list,
    // the buffs and the huds of the pet, summon, puppet and damage. The MOBA windows register under INTERFACE_END + their own offset
    // (the UI_KEY_OFFSET of each file: summon 9, puppet 10, pet 11, damage 14). The chat, the minimap and the RTS console stay.
    // (The hotkeys object stays too: it only gives up its keys in RtsView, so Escape keeps opening the menu.)
    constexpr DWORD RTS_HIDDEN_KEYS[] =
    {
        INTERFACE_MAINFRAME,
        INTERFACE_SKILL_LIST,
        INTERFACE_BUFF_WINDOW,
        INTERFACE_END + 9,
        INTERFACE_END + 10,
        INTERFACE_END + 11,
        INTERFACE_END + 14,
    };

    // The chat and system message windows. While the MOBA shop panel is open they are drawn first, so the panel covers them
    // (the server notices and the "27 zen" lines used to be drawn over the shop and cut its text).
    bool IsMessageWindow(INewUIBase* pUIObj)
    {
        return pUIObj == static_cast<INewUIBase*>(g_pChatListBox) || pUIObj == static_cast<INewUIBase*>(g_pSystemLogBox);
    }

    // Whether the object is part of the hero HUD that the RTS view hides (nothing is hidden outside it).
    bool HiddenByRtsView(CNewUIManager& manager, CNewUIObj* pUIObj)
    {
        if (!World::Moba::Commander::RtsView())
            return false;

        for (const DWORD key : RTS_HIDDEN_KEYS)
        {
            if (manager.FindUIObj(key) == pUIObj)
                return true;
        }
        return false;
    }
}

SEASON3B::CNewUIManager::CNewUIManager()
{
    m_pActiveMouseUIObj = NULL;
    m_pActiveKeyUIObj = NULL;
#ifdef PBG_MOD_STAMINA_UI
    m_nShowUICnt = 0;
#endif //PBG_MOD_STAMINA_UI
}

SEASON3B::CNewUIManager::~CNewUIManager()
{
    RemoveAllUIObjs();
}

void SEASON3B::CNewUIManager::AddUIObj(DWORD dwKey, CNewUIObj* pUIObj)
{
    auto mi = m_mapUI.find(dwKey);
    if (mi == m_mapUI.end())
    {
        m_vecUI.push_back(pUIObj);
        m_mapUI.insert(type_map_uibase::value_type(dwKey, pUIObj));
    }
}

void SEASON3B::CNewUIManager::RemoveUIObj(DWORD dwKey)
{
    auto mi = m_mapUI.find(dwKey);
    if (mi != m_mapUI.end())
    {
        auto vi = std::find(m_vecUI.begin(), m_vecUI.end(), (*mi).second);
        if (vi != m_vecUI.end())
        {
            m_vecUI.erase(vi);
        }
        m_mapUI.erase(mi);
    }
}

void SEASON3B::CNewUIManager::RemoveUIObj(CNewUIObj* pUIObj)
{
    auto mi = m_mapUI.begin();
    for (; mi != m_mapUI.end(); mi++)
    {
        if ((*mi).second == pUIObj)
        {
            m_mapUI.erase(mi);
            break;
        }
    }

    auto vi = std::find(m_vecUI.begin(), m_vecUI.end(), pUIObj);
    if (vi != m_vecUI.end())
    {
        m_vecUI.erase(vi);
    }
}

void SEASON3B::CNewUIManager::RemoveAllUIObjs()
{
#if defined(_DEBUG)

    {
        unsigned int uiUIManageCNT = m_mapUI.size();

        type_map_uibase::iterator mi = m_mapUI.begin();
        for (; mi != m_mapUI.end(); ++mi)
        {
            DWORD dwKey = (*mi).first;
            CNewUIObj* pUIObj = (*mi).second;
            if (pUIObj != NULL)
            {
                __TraceF(TEXT("UIKEY(%d) : mapUI \n"), uiUIManageCNT, dwKey);
            }
        }

        type_vector_uibase::iterator vi = m_vecUI.begin();
        for (; vi < m_vecUI.end(); ++vi)
        {
            CNewUIObj* pUIObj = (*vi);
            if (pUIObj != NULL)
            {
                __TraceF(TEXT("vecUI \n"), uiUIManageCNT);
            }
        }
    }

#endif // defined(_DEBUG)
    m_vecUI.clear();
    m_mapUI.clear();
}

CNewUIObj* SEASON3B::CNewUIManager::FindUIObj(DWORD dwKey)
{
    auto mi = m_mapUI.find(dwKey);
    if (mi != m_mapUI.end())
        return (*mi).second;
    return NULL;
}

bool SEASON3B::CNewUIManager::UpdateMouseEvent()
{
    m_pActiveMouseUIObj = NULL;

    // MOBA corner minimap: while its options panel is open or a drag is under way it keeps the mouse
    // even over other windows; otherwise the windows are served first (see below).
    if (g_pNewUIMiniMap && g_pNewUIMiniMap->CornerMouseBusy() && g_pNewUIMiniMap->UpdateCornerMouse())
    {
        // CheckMouseUse() reads this: without it the click also walks the hero.
        m_pActiveMouseUIObj = g_pNewUIMiniMap;
        return false;
    }

    std::sort(m_vecUI.begin(), m_vecUI.end(), CompareLayerDepthReverse);
    auto vecUI = m_vecUI;

    auto vi = vecUI.begin();
    vi = vecUI.begin();
    for (; vi != vecUI.end(); vi++)
    {
        if ((*vi)->IsVisible() && !HiddenByRtsView(*this, *vi))
        {
            CNewUIObj* obj_backup = (*vi);
            bool bResult = (*vi)->UpdateMouseEvent();

            auto vi2 = std::find(vecUI.begin(),vecUI.end(), obj_backup);
            if (vi2 != vecUI.end())
            {
                vi = vi2;
            }
            else
            {
                break;
            }

            if (bResult == false)
            {
                m_pActiveMouseUIObj = *vi;
                return false;
            }
        }
    }

    // No window used the mouse: the corner minimap (map clicks, wheel zoom, gear, size handle) gets its turn.
    // It is drawn below every window, so a window which overlaps it (e.g. the character window with its "+"
    // buttons) must receive the click, not the map behind it.
    if (g_pNewUIMiniMap && g_pNewUIMiniMap->UpdateCornerMouse())
    {
        m_pActiveMouseUIObj = g_pNewUIMiniMap;
        return false;
    }

    return true;
}

bool SEASON3B::CNewUIManager::UpdateKeyEvent()
{
    m_pActiveKeyUIObj = NULL;
    std::sort(m_vecUI.begin(), m_vecUI.end(), CompareKeyEventOrder);

    auto vecUI = m_vecUI;

    // Portable text fields (issue #447) don't take Win32 focus, so GetFocus()
    // can't tell which widget owns the keyboard. When a field is focused, use
    // its stable identity (matches the owning widget's GetRelatedWnd(), which it
    // set to the same handle); otherwise fall back to the window focus. This
    // keeps game hotkeys from firing while the player is typing.
    CUITextInputBox* pFocusedField = CUITextInputBox::GetFocusedPortable();
    const HWND hFocus = pFocusedField ? reinterpret_cast<HWND>(pFocusedField) : GetFocus();

    auto vi = vecUI.begin();
    for (; vi != vecUI.end(); vi++)
    {
        HWND hRelatedWnd = (*vi)->GetRelatedWnd();
        if (NULL == hRelatedWnd)
        {
            hRelatedWnd = g_hWnd;
        }

        HWND hWnd = hFocus;

        if ((*vi)->IsEnabled() && hWnd == hRelatedWnd && !HiddenByRtsView(*this, *vi))
        {
            if (false == (*vi)->UpdateKeyEvent())
            {
                m_pActiveKeyUIObj = (*vi);
                return false;		//. stop calling UpdateKeyEvent functions
            }
        }
    }
    return true;
}

bool SEASON3B::CNewUIManager::Update()
{
    std::sort(m_vecUI.begin(), m_vecUI.end(), CompareLayerDepth);

    auto vi = m_vecUI.begin();
    for (; vi != m_vecUI.end(); vi++)
    {
        if ((*vi)->IsEnabled())
        {
            if (false == (*vi)->Update())
            {
                return false;		//. stop calling Update functions
            }
        }
    }

    return true;
}

bool SEASON3B::CNewUIManager::Render()
{
    std::sort(m_vecUI.begin(), m_vecUI.end(), CompareLayerDepth);
    auto vecUI = m_vecUI;

    // The MOBA arena's always-on corner minimap is drawn here, interleaved by
    // layer depth, so it behaves as if it had a depth of ~2.0: below every
    // window the player opens (inventory 4.2, character/stats 5.1, skill list
    // 5.2, shops, ...) and above the base HUD. RenderCornerOverlayIfActive is a
    // no-op off the arena or while the full Tab map is open.
    bool bCornerMinimapDrawn = false;
    const bool messagesBehind = UI::Moba::ShopPanel::Active();
    if (messagesBehind)
    {
        for (auto* pUIObj : vecUI)
        {
            if (IsMessageWindow(pUIObj) && pUIObj->IsVisible())
                pUIObj->Render();
        }
    }

    auto vi = vecUI.begin();
    for (; vi != vecUI.end(); vi++)
    {
        if (!bCornerMinimapDrawn && (*vi)->GetLayerDepth() > 2.0f)
        {
            g_pNewUIMiniMap->RenderCornerOverlayIfActive();
            bCornerMinimapDrawn = true;
        }

        if (messagesBehind && IsMessageWindow(*vi))
            continue;

        if ((*vi)->IsVisible() && !HiddenByRtsView(*this, *vi))
        {
            (*vi)->Render();
        }
    }

    if (!bCornerMinimapDrawn)
    {
        g_pNewUIMiniMap->RenderCornerOverlayIfActive();
    }

    if (!messagesBehind)
        World::Moba::Banner::Render();

    World::MuNormal::BossBanner::Render();
    World::MuNormal::BossVault::Render();

    return true;
}

CNewUIObj* SEASON3B::CNewUIManager::GetActiveMouseUIObj()
{
    return m_pActiveMouseUIObj;
}

CNewUIObj* SEASON3B::CNewUIManager::GetActiveKeyUIObj()
{
    return m_pActiveKeyUIObj;
}

void SEASON3B::CNewUIManager::ResetActiveUIObj()
{
    m_pActiveMouseUIObj = NULL;
    m_pActiveKeyUIObj = NULL;
}

bool SEASON3B::CNewUIManager::IsInterfaceVisible(DWORD dwKey)
{
    CNewUIObj* pObj = FindUIObj(dwKey);
    if (NULL == pObj)
    {
        return false;
    }
    return pObj->IsVisible();
}

bool SEASON3B::CNewUIManager::IsInterfaceEnabled(DWORD dwKey)
{
    CNewUIObj* pObj = FindUIObj(dwKey);
    if (NULL == pObj)
        return false;
    return pObj->IsEnabled();
}

void SEASON3B::CNewUIManager::ShowInterface(DWORD dwKey, bool bShow/* = true*/)
{
    CNewUIObj* pObj = FindUIObj(dwKey);
    if (NULL != pObj)
        pObj->Show(bShow);
}

void SEASON3B::CNewUIManager::EnableInterface(DWORD dwKey, bool bEnable/* = true*/)
{
    CNewUIObj* pObj = FindUIObj(dwKey);
    if (NULL != pObj)
        pObj->Enable(bEnable);
}

void SEASON3B::CNewUIManager::ShowAllInterfaces(bool bShow/* = true*/)
{
    auto mi = m_mapUI.begin();
    for (; mi != m_mapUI.end(); mi++)
        (*mi).second->Show(bShow);
}

void SEASON3B::CNewUIManager::EnableAllInterfaces(bool bEnable/* = true*/)
{
    auto mi = m_mapUI.begin();
    for (; mi != m_mapUI.end(); mi++)
        (*mi).second->Show(bEnable);
}

bool SEASON3B::CNewUIManager::CompareLayerDepth(INewUIBase* pObj1, INewUIBase* pObj2)
{
    return pObj1->GetLayerDepth() < pObj2->GetLayerDepth();
}

bool SEASON3B::CNewUIManager::CompareLayerDepthReverse(INewUIBase* pObj1, INewUIBase* pObj2)
{
    return pObj1->GetLayerDepth() > pObj2->GetLayerDepth();
}

bool SEASON3B::CNewUIManager::CompareKeyEventOrder(INewUIBase* pObj1, INewUIBase* pObj2)
{
    return pObj1->GetKeyEventOrder() > pObj2->GetKeyEventOrder();
}

#ifdef PBG_MOD_STAMINA_UI
int SEASON3B::CNewUIManager::GetShowUICnt()
{
    int m_nShowUICnt = 0;
    // How many of certain interfaces are open
    for (int i = INTERFACE_PARTY; i < INTERFACE_CHARACTER + 1; ++i)
    {
        if (IsInterfaceVisible(i))
            m_nShowUICnt++;
    }
    return m_nShowUICnt;
}
#endif //PBG_MOD_STAMINA_UI