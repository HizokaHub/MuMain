// NewUIMainFrameWindow.h: interface for the CNewUIMainFrameWindow class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_NEWUIMAINFRAMEWINDOW_H__46A029CA_44A5_4050_9216_FA8A25EC4629__INCLUDED_)
#define AFX_NEWUIMAINFRAMEWINDOW_H__46A029CA_44A5_4050_9216_FA8A25EC4629__INCLUDED_

#pragma once

#include "UI/NewUI/NewUIBase.h"
#include "Render/Textures/ZzzTexture.h"
#include "UI/NewUI/NewUI3DRenderMng.h"
#include "UI/NewUI/Widgets/NewUIButton.h"
#include "UI/NewUI/HUD/MobaBarSlots.h"

namespace SEASON3B
{
    enum
    {
        HOTKEY_Q = 0,
        HOTKEY_W,
        HOTKEY_E,
        HOTKEY_R,
        HOTKEY_COUNT
    };

    enum
    {
#ifdef PBG_ADD_INGAMESHOP_UI_MAINFRAME
        MAINFRAME_BTN_PARTCHARGE = 0,
#endif //defined PBG_ADD_INGAMESHOP_UI_MAINFRAME
        MAINFRAME_BTN_CHAINFO,
        MAINFRAME_BTN_MYINVEN,
        MAINFRAME_BTN_FRIEND,
        MAINFRAME_BTN_WINDOW,
    };

    enum KINDOFSKILL
    {
        KOS_COMMAND = 1,
        KOS_SKILL1,
        KOS_SKILL2,
        KOS_SKILL3,
    };

    class CNewUIItemHotKey
    {
    public:
        CNewUIItemHotKey();
        virtual ~CNewUIItemHotKey();

        bool UpdateKeyEvent();
        // Custom MOBA game mode: drag an item from the inventory onto a Q/W/E/R slot
        // to bind it (the item is not consumed / moved, only its type is recorded).
        bool UpdateMouseEvent();

        void SetHotKey(int iHotKey, int iItemType, int iItemLevel);
        int GetHotKey(int iHotKey);
        int GetHotKeyLevel(int iHotKey);
        void UseItemRButton();
        void RenderItems();
        void RenderItemCount();

    private:
        int GetHotKeyItemIndex(int iType, bool bItemCount = false);
        bool GetHotKeyCommonItem(IN int iHotKey, OUT int& iStart, OUT int& iEnd);
        int GetHotKeyItemCount(int iType);

        int m_iHotKeyItemType[HOTKEY_COUNT];
        int m_iHotKeyItemLevel[HOTKEY_COUNT];
    };

    class CNewUISkillList : public CNewUIObj
    {
        enum
        {
            SKILLHOTKEY_COUNT = 10
        };
        enum EVENT_STATE
        {
            EVENT_NONE = 0,

            // currentskill
            EVENT_BTN_HOVER_CURRENTSKILL,
            EVENT_BTN_DOWN_CURRENTSKILL,

            // skillhotkey
            EVENT_BTN_HOVER_SKILLHOTKEY,
            EVENT_BTN_DOWN_SKILLHOTKEY,

            // skilllist
            EVENT_BTN_HOVER_SKILLLIST,
            EVENT_BTN_DOWN_SKILLLIST,
        };

    public:
        enum IMAGE_LIST
        {
            IMAGE_SKILL1 = BITMAP_INTERFACE_NEW_SKILLICON_BEGIN,
            IMAGE_SKILL2,
            IMAGE_COMMAND,
            IMAGE_SKILL3,
            IMAGE_SKILLBOX,
            IMAGE_SKILLBOX_USE,
            IMAGE_NON_SKILL1,
            IMAGE_NON_SKILL2,
            IMAGE_NON_COMMAND,
            IMAGE_NON_SKILL3,
        };

        CNewUISkillList();
        virtual ~CNewUISkillList();

        bool Create(CNewUIManager* pNewUIMng, CNewUI3DRenderMng* pNewUI3DRenderMng);
        void Release();

        bool UpdateMouseEvent();
        bool UpdateKeyEvent();
        bool Update();
        bool Render();
        void RenderSkillInfo();
        float GetLayerDepth();		// 10.6f

        WORD GetHeroPriorSkill();
        void SetHeroPriorSkill(BYTE bySkill);

        void Reset();

        void SetHotKey(int iHotKey, int iSkillType);
        int GetHotKey(int iHotKey);
        int GetSkillIndex(int iSkillType);
        void RenderCurrentSkillAndHotSkillList();

        // Custom MOBA game mode: one-shot fill of the empty skill bar with the
        // champion's learned skills on entering a match.
        void EnsureMobaDefaultBar();
        void ResetMobaBarSkills();   // the skills go back to where the key preset puts them (the potions, the ward and the sweeper stay)

        bool IsSkillListUp();

        static void UI2DEffectCallback(LPVOID pClass, DWORD dwParamA, DWORD dwParamB);

    private:
        void LoadImages();
        void UnloadImages();
        bool IsArrayUp(BYTE bySkill);
        bool IsArrayIn(BYTE bySkill);
        void UseHotKey(int iHotKey);
        void UseSkillIndex(int iSkillIndex);

        // Custom MOBA game mode: the 17 slots of the action bar (see MobaBarSlots.h).
        UI::Moba::BarSlots::Action BarActionAt(int slot) const;
        int BarSkillIndexAt(int slot) const;
        void SetBarAction(int slot, const UI::Moba::BarSlots::Action& action);
        void SwapBarSlots(int slotA, int slotB);
        bool PlaceOnBar(int slot, const UI::Moba::BarSlots::Action& action);
        void UseBarSlot(int slot);
        bool DropPickedItemOnBar(int slot);
        void RenderMobaBar();
        void RenderMobaSlot(int slot);
        void RenderBarSkill(int iSkillIndex, float x, float y, float width, float height);

        void RenderSkillIcon(int iIndex, float x, float y, float width, float height);
        void RenderSkillDelay(int iIndex, float x, float y, float width, float height);
        void RenderPetSkill();

        void ResetMouseLButton();

    private:
        CNewUIManager* m_pNewUIMng;
        CNewUI3DRenderMng* m_pNewUI3DRenderMng;

        bool m_bHotKeySkillListUp;
        int m_iHotKeySkillType[SKILLHOTKEY_COUNT];

        bool m_bSkillList;

        bool m_bRenderSkillInfo;
        int m_iRenderSkillInfoType;
        int m_iRenderSkillInfoPosX;
        int m_iRenderSkillInfoPosY;

        EVENT_STATE m_EventState;
        WORD m_wHeroPriorSkill;

        // Custom MOBA game mode: clickable "+" boxes drawn over each skill in the skill
        // window while there are unspent champion skill points. Populated in Render(),
        // consumed in UpdateMouseEvent().
        struct MobaPlusBox { int skillNumber; float x, y, w, h; };
        MobaPlusBox m_MobaPlusBox[32];      // in the skill window
        int m_MobaPlusBoxCount = 0;
        MobaPlusBox m_MobaBarPlusBox[UI::Moba::BarSlots::SLOT_COUNT];   // on the bottom action bar
        int m_MobaBarPlusBoxCount = 0;

        // Custom MOBA game mode: index of the bar slot (0..16) a drag started from,
        // -1 when no drag is in progress. Drag slot->slot swaps; drag from the skill
        // window drops onto a slot.
        int m_iMobaBarDragFrom = -1;
    };

    class CNewUIMainFrameWindow : public CNewUIObj, public INewUI3DRenderObj
    {
    public:
        enum IMAGE_LIST
        {
            IMAGE_MENU_1 = BITMAP_INTERFACE_NEW_MAINFRAME_BEGIN,	// newui_menu01.jpg
            IMAGE_MENU_2,		// newui_menu02.jpg
            IMAGE_MENU_3,		// newui_menu03.jpg
            IMAGE_MENU_2_1,
            IMAGE_GAUGE_BLUE,	// newui_menu_blue.tga
            IMAGE_GAUGE_GREEN,	// newui_menu_green.tga
            IMAGE_GAUGE_RED,	// newui_menu_red.tga
            IMAGE_GAUGE_AG,		// newui_menu_AG.tga
            IMAGE_GAUGE_SD,		// newui_menu_SD.tga
            IMAGE_GAUGE_EXBAR,	// newui_Exbar.jpg
            IMAGE_MASTER_GAUGE_BAR,	// Exbar_Master.jpg
#ifdef PBG_ADD_INGAMESHOP_UI_MAINFRAME
            IMAGE_MENU_BTN_CSHOP,
#endif //defined PBG_ADD_INGAMESHOP_UI_MAINFRAME
            IMAGE_MENU_BTN_CHAINFO,
            IMAGE_MENU_BTN_MYINVEN,
            IMAGE_MENU_BTN_FRIEND,
            IMAGE_MENU_BTN_WINDOW,
        };

        CNewUIMainFrameWindow();
        virtual ~CNewUIMainFrameWindow();

        bool Create(CNewUIManager* pNewUIMng, CNewUI3DRenderMng* pNewUI3DRenderMng);
        void Release();

        bool UpdateMouseEvent();
        bool UpdateKeyEvent();
        bool Update();
        bool Render();
        void Render3D();

        bool IsVisible() const;

        float GetLayerDepth();		// 10.2f
        float GetKeyEventOrder();	// 7.f

        void SetItemHotKey(int iHotKey, int iItemType, int iItemLevel);
        int GetItemHotKey(int iHotKey);
        int GetItemHotKeyLevel(int iHotKey);
        void UseHotKeyItemRButton();
        //void RenderHotKeyItems();
        void UpdateItemHotKey();

        void ResetSkillHotKey();
        void SetSkillHotKey(int iHotKey, int iSkillType);
        int GetSkillHotKey(int iHotKey);
        int GetSkillHotKeyIndex(int iSkillType);

        void SetPreExp_Wide(__int64 dwPreExp);
        void SetGetExp_Wide(__int64 dwGetExp);

        void SetPreExp(__int64 dwPreExp);
        void SetGetExp(__int64 dwGetExp);

        // buttons
        void SetBtnState(int iBtnType, bool bStateDown);

        static void UI2DEffectCallback(LPVOID pClass, DWORD dwParamA, DWORD dwParamB);

    private:
        void SetButtonInfo();

        void LoadImages();
        void UnloadImages();

        bool BtnProcess();

        void RenderFrame();
        void RenderLifeMana();
        void RenderGuageAG();
        void RenderGuageSD();
        void RenderExperience();
        void RenderHotKeyItemCount();
        void RenderButtons();
        void RenderCharInfoButton();
        void RenderFriendButton();
        void RenderFriendButtonState();

    public:
        __int64	m_loPreExp;
        __int64	m_loGetExp;

    private:
        CNewUIManager* m_pNewUIMng;
        CNewUI3DRenderMng* m_pNewUI3DRenderMng;

        CNewUIItemHotKey m_ItemHotKey;

        bool m_bExpEffect;
        DWORD m_dwExpEffectTime;

        __int64 m_dwPreExp;
        __int64 m_dwGetExp;

#ifdef PBG_ADD_INGAMESHOP_UI_MAINFRAME
        CNewUIButton m_BtnCShop;
#endif //defined PBG_ADD_INGAMESHOP_UI_MAINFRAME
        CNewUIButton m_BtnChaInfo;
        CNewUIButton m_BtnMyInven;
        CNewUIButton m_BtnFriend;
        CNewUIButton m_BtnWindow;

        bool m_bButtonBlink;
    };
}

// The MOBA TAB scoreboard on its own (the commander's RTS view hides the main frame that normally draws it).
void RenderMobaScoreboardOverlay();

#endif // !defined(AFX_NEWUIMAINFRAMEWINDOW_H__46A029CA_44A5_4050_9216_FA8A25EC4629__INCLUDED_)
