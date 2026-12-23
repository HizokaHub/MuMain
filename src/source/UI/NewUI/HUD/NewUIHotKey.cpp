#include "stdafx.h"
#include "World/Moba/MobaPing.h"
#include "World/Moba/MobaCommander.h"   // RtsView
#include "World/Moba/MobaSummon.h"
#include "World/MuNormal/BossVault.h"
#include "World/Moba/MobaPuppet.h"
#include "GameLogic/Commands/ChatCommandCatalog.h"
#include "I18N/All.h"

#include "UI/NewUI/HUD/NewUIHotKey.h"
#include "UI/NewUI/NewUISystem.h"
#include "UI/NewUI/Dialogs/NewUICommonMessageBox.h"
#include "UI/NewUI/Dialogs/NewUICustomMessageBox.h"
#include "Audio/DSPlaySound.h"
#include "GameLogic/Events/CSChaosCastle.h"
#include "GameLogic/Events/w_CursedTemple.h"
#include "Engine/Object/ZzzInterface.h"
#include "Render/Terrain/ZzzLodTerrain.h"

#include "Render/Effects/ZzzEffect.h"
#include "UI/Legacy/UIMng.h"
#include "World/MapInfra/MapManager.h"
#include "Character/CharacterManager.h"
#include "Network/Server/WSclient.h" // g_MobaLevel (MOBA TAB = scoreboard, not minimap)
#ifdef KJH_ADD_INGAMESHOP_UI_SYSTEM
#include "GameShop/InGameShopSystem.h"
#endif // KJH_ADD_INGAMESHOP_UI_SYSTEM

#include "MUHelper/MuHelper.h"

using namespace SEASON3B;

SEASON3B::CNewUIHotKey::CNewUIHotKey() : m_pNewUIMng(NULL), m_bStateGameOver(false)
{
}

SEASON3B::CNewUIHotKey::~CNewUIHotKey()
{
    Release();
}

bool SEASON3B::CNewUIHotKey::Create(CNewUIManager* pNewUIMng)
{
    if (NULL == pNewUIMng)
        return false;

    m_pNewUIMng = pNewUIMng;
    m_pNewUIMng->AddUIObj(SEASON3B::INTERFACE_HOTKEY, this);
    Show(true);
    return true;
}

void SEASON3B::CNewUIHotKey::Release()
{
    if (m_pNewUIMng)
    {
        m_pNewUIMng->RemoveUIObj(this);
        m_pNewUIMng = NULL;
    }
}

bool SEASON3B::CNewUIHotKey::UpdateMouseEvent()
{
    if (g_isCharacterBuff((&Hero->Object), eBuff_DuelWatch))
    {
        return true;
    }

    if (SelectedCharacter >= 0)
    {
        if (SEASON3B::IsRepeat(VK_MENU) && SEASON3B::IsRelease(VK_RBUTTON)
            && gMapManager.InChaosCastle() == false
            && gMapManager.IsCursedTemple() == false
            )
        {
            CHARACTER* pCha = &CharactersClient[SelectedCharacter];

            if (pCha->Object.Kind != KIND_PLAYER)
            {
                return false;
            }

            if ((pCha->Object.SubType == MODEL_XMAS_EVENT_CHA_DEER)
                || (pCha->Object.SubType == MODEL_XMAS_EVENT_CHA_SNOWMAN)
                || (pCha->Object.SubType == MODEL_XMAS_EVENT_CHA_SSANTA)
                )
            {
                return false;
            }

            if (::IsStrifeMap(gMapManager.WorldActive) && Hero->m_byGensInfluence != pCha->m_byGensInfluence)
                return false;

            float fPos_x = pCha->Object.Position[0] - Hero->Object.Position[0];
            float fPos_y = pCha->Object.Position[1] - Hero->Object.Position[1];
            float fDistance = sqrtf((fPos_x * fPos_x) + (fPos_y * fPos_y));

            if (fDistance < 300.f)
            {
                int x, y;
                x = MouseX + 10;
                y = MouseY - 50;
                if (y < 0)
                {
                    y = 0;
                }
                g_pQuickCommand->OpenQuickCommand(pCha->ID, SelectedCharacter, x, y);
            }
            else
            {
                g_pSystemLogBox->AddText(I18N::Game::ItCannotBeUsedDueToTheDistance, SEASON3B::TYPE_ERROR_MESSAGE);
                g_pQuickCommand->CloseQuickCommand();
            }

            return false;
        }
    }

    return true;
}

bool SEASON3B::CNewUIHotKey::UpdateKeyEvent()
{
    // MOBA teleport scroll: a left click on an (allied) minion picks it as the destination.
    if (TrySendMobaTeleportClick())
    {
        return false;
    }

    if (g_MobaTeleportTargeting && SEASON3B::IsPress(VK_ESCAPE))
    {
        g_MobaTeleportTargeting = false; // cancel the targeting (the server drops it after 15 s)
        return false;
    }

    if (SEASON3B::IsPress(VK_ESCAPE) && World::MuNormal::BossVault::Close())
    {
        return false;
    }

    if (SEASON3B::IsPress(VK_ESCAPE) == true)
    {
        if (g_MessageBox->IsEmpty())
        {
            SEASON3B::CreateMessageBox(MSGBOX_LAYOUT_CLASS(SEASON3B::CSystemMenuMsgBoxLayout));
            PlayBuffer(SOUND_CLICK01);
            return false;
        }
    }

    // The commander's RTS view: the keys of the hero (windows, potions, camera, ...) are not used; only Escape (the menu, above) works.
    if (World::Moba::Commander::RtsView())
    {
        return true;
    }

    if (m_bStateGameOver == true)
    {
        return false;
    }

    if (SEASON3B::IsPress(VK_TAB) == false && g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_MINI_MAP) == true)
    {
        return false;
    }

    if (g_isCharacterBuff((&Hero->Object), eBuff_DuelWatch))
    {
        if (SEASON3B::IsPress('M') == true)
        {
            g_pNewUISystem->Toggle(SEASON3B::INTERFACE_MOVEMAP);
            PlayBuffer(SOUND_CLICK01);
        }
        return false;
    }

    if (AutoGetItem() == true)
    {
        return false;
    }

    if (CanUpdateKeyEventRelatedMyInventory() == true)
    {
        if ((SEASON3B::IsPress('I') && g_MobaLevel <= 0) || SEASON3B::IsPress('V'))
        {
            if (g_pNPCShop->IsSellingItem() == false)
            {
                g_pNewUISystem->Toggle(SEASON3B::INTERFACE_INVENTORY);
                PlayBuffer(SOUND_CLICK01);
                return false;
            }
        }

        return true;
    }
    else if (CanUpdateKeyEvent() == false)
    {
        return true;
    }

    if (SEASON3B::IsPress('F') && g_MobaLevel <= 0)
    {
        if (gMapManager.InChaosCastle() == true)
        {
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
        return false;
    }
    else if ((SEASON3B::IsPress('I') && g_MobaLevel <= 0) || SEASON3B::IsPress('V'))
    {
        if (g_pNPCShop->IsSellingItem() == false)
        {
            g_pNewUISystem->Toggle(SEASON3B::INTERFACE_INVENTORY);
            PlayBuffer(SOUND_CLICK01);
            return false;
        }
    }
    else if (SEASON3B::IsPress('C'))
    {
        g_pNewUISystem->Toggle(SEASON3B::INTERFACE_CHARACTER);
        PlayBuffer(SOUND_CLICK01);
        return false;
    }
    else if (SEASON3B::IsPress('T') && g_MobaLevel <= 0)   // in a MOBA match T is a slot of the action bar and the quests are on U
    {
        g_pNewUISystem->Toggle(SEASON3B::INTERFACE_MYQUEST);
        PlayBuffer(SOUND_CLICK01);
        return false;
    }
    else if (SEASON3B::IsPress('P'))
    {
        g_pNewUISystem->Toggle(SEASON3B::INTERFACE_PARTY);
        PlayBuffer(SOUND_CLICK01);
        return false;
    }
    else if (SEASON3B::IsPress('G') && !World::Moba::Ping::KeysReserved())
    {
        g_pNewUISystem->Toggle(SEASON3B::INTERFACE_GUILDINFO);
        PlayBuffer(SOUND_CLICK01);
        return false;
    }
    else if (SEASON3B::IsPress('A'))
    {
        if (gCharacterManager.IsMasterLevel(Hero->Class) == true
            && Hero->Class != CLASS_TEMPLENIGHT)
        {
            g_pNewUISystem->Toggle(SEASON3B::INTERFACE_MASTER_LEVEL);
        }

        PlayBuffer(SOUND_CLICK01);

        return false;
    }
    else if (SEASON3B::IsPress('U'))
    {
        g_pNewUISystem->Toggle(g_MobaLevel > 0 ? SEASON3B::INTERFACE_MYQUEST : SEASON3B::INTERFACE_WINDOW_MENU);
        PlayBuffer(SOUND_CLICK01);
        return false;
    }
    else if (g_MobaLevel <= 0 && gMapManager.InChaosCastle() == false && SEASON3B::IsPress('D'))   // in a MOBA match D is a slot of the action bar
    {
        if (::IsStrifeMap(gMapManager.WorldActive))
        {
            if (g_pSystemLogBox->CheckChatRedundancy(I18N::Game::TheCommandWindowCannotBeActivatedInBattleZone) == FALSE)
                g_pSystemLogBox->AddText(I18N::Game::TheCommandWindowCannotBeActivatedInBattleZone, SEASON3B::TYPE_SYSTEM_MESSAGE);
        }
        else
        {
            g_pNewUISystem->Toggle(SEASON3B::INTERFACE_COMMAND);
            PlayBuffer(SOUND_CLICK01);
        }

        return false;
    }
    else if (SEASON3B::IsPress(VK_F1) == true)
    {
        g_pNewUISystem->Toggle(SEASON3B::INTERFACE_HELP);
        PlayBuffer(SOUND_CLICK01);
        return false;
    }
    else if (SEASON3B::IsPress('J') == true)
    {
        // Only servers which offer their chat commands have something to show.
        if (GameLogic::Commands::Catalog().IsAvailable())
        {
            g_pNewUISystem->Toggle(SEASON3B::INTERFACE_COMMAND_LIST);
            PlayBuffer(SOUND_CLICK01);
        }

        return false;
    }
    else if (SEASON3B::IsPress('M') == true)
    {
        g_pNewUISystem->Toggle(SEASON3B::INTERFACE_MOVEMAP);
        PlayBuffer(SOUND_CLICK01);

        return false;
    }
    else if (SEASON3B::IsPress(VK_TAB) == true && gMapManager.InBattleCastle() == true)
    {
        g_pNewUISystem->Toggle(SEASON3B::INTERFACE_SIEGEWARFARE);
        PlayBuffer(SOUND_CLICK01);
        return false;
    }
    else if (SEASON3B::IsPress(VK_TAB) == true && g_MobaLevel <= 0)
    {
        // In a MOBA match TAB is the hold-to-show scoreboard (see RenderMobaScoreboard),
        // not the minimap toggle.
        if (g_pNewUIMiniMap->m_bSuccess == false)
        {
            g_pNewUISystem->Hide(SEASON3B::INTERFACE_MINI_MAP);
        }
        else
            g_pNewUISystem->Toggle(SEASON3B::INTERFACE_MINI_MAP);
        PlayBuffer(SOUND_CLICK01);
        return false;
    }
    else if (SEASON3B::IsPress('X') && g_MobaLevel > 0 && !g_pChatInputBox->HaveFocus())
    {
        // In a MOBA match X commands the creature of the Elf; pressed again it stays where it is.
        World::Moba::Summon::ToggleControl();
        return false;
    }
#ifdef PBG_ADD_INGAMESHOP_UI_MAINFRAME
    else if (SEASON3B::IsPress('X') == true)
    {
        g_ConsoleDebug->Write(MCD_NORMAL, L"InGameShopStatue.Txt CallStack - CNewUIHotKey.UpdateKeyEvent()");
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
            if (g_InGameShopSystem->BannerDownload() == true)
            {
                g_pInGameShop->InitBanner(g_InGameShopSystem->GetBannerFileName(), g_InGameShopSystem->GetBannerURL());
            }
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

        return false;
    }
#endif // PBG_ADD_INGAMESHOP_UI_MAINFRAME
    else if (SEASON3B::IsPress('B') && g_MobaLevel > 0 && !g_pChatInputBox->HaveFocus())
    {
        // In a MOBA match B is the recall (channelled teleport to base), not the Gens ranking. While controlling a teammate it is his recall.
        if (World::Moba::Puppet::Controlling())
            World::Moba::Puppet::Recall();
        else
            SendMobaRecall();
        return false;
    }
    else if (SEASON3B::IsPress('B'))
    {
        if (!g_pNewUIGensRanking->SetGensInfo())
            return false;

        g_pNewUISystem->Toggle(SEASON3B::INTERFACE_GENSRANKING);
        PlayBuffer(SOUND_CLICK01);
        return false;
    }
    else if (SEASON3B::IsPress(VK_HOME) && !g_pChatInputBox->HaveFocus())
    {
        MUHelper::g_MuHelper.Toggle();
        PlayBuffer(SOUND_CLICK01);
        return false;
    }
    else if (SEASON3B::IsPress('Z') && g_MobaLevel > 0 && World::Moba::Summon::Get().present && !g_pChatInputBox->HaveFocus())
    {
        // In a MOBA match, with a creature alive, Z calls it back to follow (otherwise it is the helper).
        World::Moba::Summon::CallBack();
        return false;
    }
    else if (SEASON3B::IsPress('Z'))
    {
        g_pNewUISystem->Toggle(SEASON3B::INTERFACE_MUHELPER);
        PlayBuffer(SOUND_CLICK01);
        return false;
    }
    return true;
}

bool SEASON3B::CNewUIHotKey::Update()
{
    return true;
}

bool SEASON3B::CNewUIHotKey::Render()
{
    return true;
}

bool SEASON3B::CNewUIHotKey::CanUpdateKeyEventRelatedMyInventory()
{
    if (g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_MIXINVENTORY)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_TRADE)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_STORAGE)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_NPCSHOP)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_MYSHOP_INVENTORY)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_PURCHASESHOP_INVENTORY)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_LUCKYITEMWND)
        )
    {
        return true;
    }
    return false;
}

bool SEASON3B::CNewUIHotKey::CanUpdateKeyEvent()
{
    if (g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_KANTURU2ND_ENTERNPC)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_CATAPULT)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_NPCQUEST)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_SENATUS)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_GATEKEEPER)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_GUARDSMAN)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_GATESWITCH)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_NPCGUILDMASTER)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_BLOODCASTLE)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_DEVILSQUARE)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_CURSEDTEMPLE_NPC)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_MASTER_LEVEL)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_DUELWATCH)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_DOPPELGANGER_NPC)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_NPC_DIALOGUE)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_QUEST_PROGRESS)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_QUEST_PROGRESS_ETC)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_GOLD_BOWMAN)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_GOLD_BOWMAN_LENA)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_LUCKYCOIN_REGISTRATION)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_EXCHANGE_LUCKYCOIN)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_EMPIREGUARDIAN_NPC)
        || g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_UNITEDMARKETPLACE_NPC_JULIA)
        )
    {
        return false;
    }

    return true;
}

float SEASON3B::CNewUIHotKey::GetLayerDepth()
{
    return 1.0f;
}

float SEASON3B::CNewUIHotKey::GetKeyEventOrder()
{
    return 1.0f;
}

void SEASON3B::CNewUIHotKey::SetStateGameOver(bool bGameOver)
{
    m_bStateGameOver = bGameOver;
}

bool SEASON3B::CNewUIHotKey::IsStateGameOver()
{
    return m_bStateGameOver;
}

bool SEASON3B::CNewUIHotKey::AutoGetItem()
{
    if (
        CNewUIInventoryCtrl::GetPickedItem() == NULL
        && SEASON3B::IsPress(VK_SPACE)
        && g_pChatInputBox->HaveFocus() == false
        && CheckMouseIn(0, 0, GetScreenWidth(), 429)
        )
    {
        for (int i = 0; i < MAX_ITEMS; ++i)
        {
            OBJECT* pObj = &Items[i].Object;
            if (pObj->Live && pObj->Visible)
            {
                vec3_t vDir;
                VectorSubtract(pObj->Position, Hero->Object.Position, vDir);
                if (VectorLength(vDir) < 300)
                {
                    Hero->MovementType = MOVEMENT_GET;
                    ItemKey = i;
                    g_bAutoGetItem = true;
                    Action(Hero, pObj, true);
                    Hero->MovementType = MOVEMENT_MOVE;
                    g_bAutoGetItem = false;

                    return true;
                }
            }
        }
    }

    return false;
}
