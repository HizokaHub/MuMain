#include "stdafx.h"
#include "UI/NewUI/HUD/MobaBarSlots.h"

#include <algorithm>
#include <string>

#include "UI/NewUI/NewUISystem.h"            // g_pSystemLogBox
#include "UI/NewUI/NewUICommon.h"            // IsPress, CheckMouseIn, RenderNumber
#include "UI/NewUI/HUD/MobaVisionSlots.h"
#include "UI/NewUI/HUD/NewUIMainFrameWindow.h"   // IMAGE_SKILLBOX
#include "UI/NewUI/Inventory/NewUIInventoryCtrl.h"
#include "UI/NewUI/Inventory/NewUIMyInventory.h"   // g_pMyInventory, CanRegisterItemHotKey
#include "UI/Legacy/UIControls.h"            // g_pRenderText
#include "App/Platform/Windows/Winmain.h"    // g_hFontBold
#include "Engine/Object/ZzzInfomation.h"
#include "Engine/Object/ZzzObject.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInterface.h"
#include "Engine/Object/ZzzInventory.h"      // SendRequestUse, RenderItem3D
#include "Render/Textures/ZzzOpenglUtil.h"   // RenderColor, EndRenderColor
#include "Character/CharacterManager.h"
#include "Network/Server/WSclient.h"         // g_MobaLevel, SendMobaVisionAction
#include "Core/Utilities/_GlobalFunctions.h"   // g_isCharacterBuff

namespace UI::Moba::BarSlots
{

namespace
{
    // --- Layout (640x480 reference screen) ---
    constexpr float NUMBERED_X0 = 4.f;
    constexpr float NUMBERED_STEP = 34.f;
    constexpr float SIDE_X0 = 4.f;
    constexpr float SIDE_STEP = 34.f;
    constexpr float SLOT_WIDTH = 32.f;
    constexpr float SLOT_HEIGHT = 38.f;
    constexpr float NUMBERED_ROW_Y = 389.f;   // the numbers and the life box are the upper row...
    constexpr float SIDE_ROW_Y = 431.f;       // ...the letters and the mana box the lower one

    constexpr int SIDE_KEYS[SIDE_COUNT] = { 'Q', 'W', 'E', 'R', 'T', 'Y', 'D', 'F', 'H' };
    constexpr const wchar_t* LABELS[SLOT_COUNT] =
    {
        L"1", L"2", L"3", L"4", L"5", L"6", L"7", L"8", L"9",
        L"Q", L"W", L"E", L"R", L"T", L"Y", L"D", L"F", L"H",
    };

    // Where the ward, the sweeper and the automatic potion start (the side slots T, Y and D).
    constexpr int DEFAULT_WARD_SLOT = NUMBERED_COUNT + 4;
    constexpr int DEFAULT_SWEEPER_SLOT = NUMBERED_COUNT + 5;
    constexpr int DEFAULT_POTION_SLOT = NUMBERED_COUNT + 6;

    // --- Keys, text and art ---
    constexpr float KEY_LABEL_INSET_X = 3.f;
    constexpr float KEY_LABEL_INSET_Y = 2.f;
    constexpr float AUTO_LABEL_INSET_Y = 14.f;
    constexpr float COUNT_RIGHT_INSET = 5.f;
    constexpr float COUNT_BOTTOM_INSET = 12.f;
    constexpr float ITEM_INSET_X = 6.f;
    constexpr float ITEM_INSET_Y = 11.f;
    constexpr float ITEM_SIZE = 20.f;
    constexpr BYTE KEY_COLOR_R = 255, KEY_COLOR_G = 220, KEY_COLOR_B = 60;
    constexpr BYTE AUTO_COLOR_R = 120, AUTO_COLOR_G = 255, AUTO_COLOR_B = 140;
    constexpr BYTE TEXT_ALPHA = 255;

    // --- Automatic drinking ---
    constexpr DWORD DRINK_INTERVAL_MS = 700;
    constexpr float NEED_FRACTION = 0.9f;   // drinks only when the bar is under this part of its maximum (a full bar never drinks)
    constexpr BYTE WARD_ACTION = 0x0D;
    constexpr BYTE SWEEPER_ACTION = 0x0E;

    // --- Saved layout (one section per champion class in %LOCALAPPDATA%\MuMoba\MobaBar.ini) ---
    constexpr const wchar_t* INI_FOLDER = L"\\MuMoba";
    constexpr const wchar_t* INI_FILE = L"\\MuMoba\\MobaBar.ini";
    constexpr const wchar_t* INI_SAVED_KEY = L"Saved";
    constexpr const wchar_t* INI_OPTIONS_SECTION = L"Options";
    constexpr const wchar_t* INI_PRESET_KEY = L"Preset";
    constexpr const wchar_t* PRESET_CLASSIC_TEXT = L"classic";
    constexpr const wchar_t* PRESET_MOBA_TEXT = L"moba";
    constexpr int INI_VALUE_LENGTH = 64;
    constexpr int INI_PATH_LENGTH = MAX_PATH;

    Action s_slots[SLOT_COUNT];
    bool s_drinking[SLOT_COUNT] = {};
    DWORD s_lastDrink = 0;
    int s_loadedClass = -1;

    enum class Category { None, Healing, Mana, Shield, Complex };
    struct TypeRange { int largest; int smallest; };

    struct Needs
    {
        bool life = false;
        bool mana = false;
        bool shield = false;
        bool Any() const { return life || mana || shield; }
    };

    enum class Outcome { NoNeed, Empty, Drank };

    Category CategoryOf(int type)
    {
        if (type >= ITEM_APPLE && type <= ITEM_LARGE_HEALING_POTION) return Category::Healing;
        if (type >= ITEM_SMALL_MANA_POTION && type <= ITEM_LARGE_MANA_POTION) return Category::Mana;
        if (type >= ITEM_SMALL_SHIELD_POTION && type <= ITEM_LARGE_SHIELD_POTION) return Category::Shield;
        if (type >= ITEM_SMALL_COMPLEX_POTION && type <= ITEM_LARGE_COMPLEX_POTION) return Category::Complex;
        return Category::None;
    }

    TypeRange RangeOf(Category category)
    {
        switch (category)
        {
        case Category::Healing: return { ITEM_LARGE_HEALING_POTION, ITEM_APPLE };
        case Category::Mana: return { ITEM_LARGE_MANA_POTION, ITEM_SMALL_MANA_POTION };
        case Category::Shield: return { ITEM_LARGE_SHIELD_POTION, ITEM_SMALL_SHIELD_POTION };
        case Category::Complex: return { ITEM_LARGE_COMPLEX_POTION, ITEM_SMALL_COMPLEX_POTION };
        default: return { 0, 1 };
        }
    }

    // The potions in the order the automatic slot tries them: combined, healing, shield, mana.
    constexpr Category AUTO_ORDER[] = { Category::Complex, Category::Healing, Category::Shield, Category::Mana };

    bool Wants(Category category, const Needs& needs)
    {
        switch (category)
        {
        case Category::Healing: return needs.life;
        case Category::Mana: return needs.mana;
        case Category::Shield: return needs.shield;
        case Category::Complex: return needs.Any();
        default: return false;
        }
    }

    bool Below(int current, int maximum)
    {
        return maximum > 0 && current > 0 && current < (int)(maximum * NEED_FRACTION);
    }

    Needs CurrentNeeds()
    {
        Needs needs;
        const bool master = gCharacterManager.IsMasterLevel(Hero->Class) == true;
        const int lifeMax = master ? (int)Master_Level_Data.wMaxLife : (int)CharacterAttribute->LifeMax;
        const int manaMax = master ? (int)Master_Level_Data.wMaxMana : (int)CharacterAttribute->ManaMax;
        const int shieldMax = master ? (int)Master_Level_Data.wMaxShield : (int)CharacterAttribute->ShieldMax;
        needs.life = Below((int)CharacterAttribute->Life, lifeMax);
        needs.mana = Below((int)CharacterAttribute->Mana, manaMax);
        needs.shield = Below((int)CharacterAttribute->Shield, shieldMax);
        return needs;
    }

    // The inventory index of the biggest potion of a category, or -1.
    int FindInBag(Category category)
    {
        const TypeRange range = RangeOf(category);
        for (int type = range.largest; type >= range.smallest; --type)
        {
            const int index = g_pMyInventory->FindItemReverseIndex((short)type);
            if (index != -1)
                return index;
        }
        return -1;
    }

    // Items that are one per slot of the bag instead of a stack.
    bool IsSingle(int type)
    {
        return type == ITEM_ALE || type == ITEM_TOWN_PORTAL_SCROLL || type == ITEM_POTION + 20;
    }

    int CountItems(int firstType, int lastType)
    {
        SEASON3B::CNewUIInventoryCtrl* bag = g_pMyInventory->GetInventoryCtrl();
        int count = 0;
        const int itemCount = (int)bag->GetNumberOfItems();
        for (int i = 0; i < itemCount; ++i)
        {
            const ITEM* item = bag->GetItem(i);
            if (item == nullptr || item->Type < firstType || item->Type > lastType)
                continue;
            count += IsSingle(item->Type) ? 1 : item->Durability;
        }
        return count;
    }

    int CountOfCategory(Category category)
    {
        const TypeRange range = RangeOf(category);
        return CountItems(range.smallest, range.largest);
    }

    int CountForSlot(const Action& action)
    {
        if (action.kind == Kind::AutoPotion)
        {
            int total = 0;
            for (Category category : AUTO_ORDER)
                total += CountOfCategory(category);
            return total;
        }

        const Category category = CategoryOf(action.value);
        return category == Category::None ? CountItems(action.value, action.value) : CountOfCategory(category);
    }

    void Say(const wchar_t* text)
    {
        g_pSystemLogBox->AddText(text, SEASON3B::TYPE_SYSTEM_MESSAGE);
    }

    Outcome DrinkCategory(Category category)
    {
        const int index = FindInBag(category);
        if (index == -1)
            return Outcome::Empty;
        if (!Wants(category, CurrentNeeds()))
            return Outcome::NoNeed;

        SendRequestUse(index, 0);
        return Outcome::Drank;
    }

    Outcome DrinkAuto()
    {
        const Needs needs = CurrentNeeds();
        bool anyInBag = false;
        for (Category category : AUTO_ORDER)
        {
            const int index = FindInBag(category);
            if (index == -1)
                continue;

            anyInBag = true;
            if (Wants(category, needs))
            {
                SendRequestUse(index, 0);
                return Outcome::Drank;
            }
        }
        return anyInBag ? Outcome::NoNeed : Outcome::Empty;
    }

    Outcome Drink(const Action& action)
    {
        if (action.kind == Kind::AutoPotion)
            return DrinkAuto();
        return DrinkCategory(CategoryOf(action.value));
    }

    bool IsDrinkable(const Action& action)
    {
        if (action.kind == Kind::AutoPotion)
            return true;
        return action.kind == Kind::Item && CategoryOf(action.value) != Category::None;
    }

    void UseOnce(const Action& action)
    {
        const int index = g_pMyInventory->FindItemReverseIndex((short)action.value);
        if (index == -1)
        {
            Say(L"No te quedan de ese item.");
            return;
        }
        SendRequestUse(index, 0);
    }

    void ToggleDrinking(int slot)
    {
        if (s_drinking[slot])
        {
            s_drinking[slot] = false;
            Say(L"Poteo automatico apagado.");
            return;
        }
        if (CountForSlot(s_slots[slot]) <= 0)
        {
            Say(L"No te quedan pociones de ese tipo.");
            return;
        }
        s_drinking[slot] = true;
        s_lastDrink = 0;   // the first drink is at once
        Say(L"Poteo automatico encendido: bebe solo si hace falta. Pulsa de nuevo para apagarlo.");
    }

    // --- Saved layout ---
    std::wstring IniPath()
    {
        wchar_t base[INI_PATH_LENGTH] = {};
        if (GetEnvironmentVariableW(L"LOCALAPPDATA", base, INI_PATH_LENGTH) == 0)
            return std::wstring();
        return std::wstring(base) + INI_FILE;
    }

    std::wstring SectionName(int heroClass)
    {
        return L"Layout4Class" + std::to_wstring(heroClass);   // layout 4: nine numbered slots above, nine letter slots below
    }

    void ApplyDefaults()
    {
        for (int i = 0; i < SLOT_COUNT; ++i)
        {
            s_slots[i] = Action();
            s_drinking[i] = false;
        }
        s_slots[DEFAULT_POTION_SLOT] = { Kind::AutoPotion, 0, 0 };
        s_slots[DEFAULT_SWEEPER_SLOT] = { Kind::Sweeper, 0, 0 };
        s_slots[DEFAULT_WARD_SLOT] = { Kind::Ward, 0, 0 };
    }

    bool ParseAction(const wchar_t* text, Action& action)
    {
        int kind = 0, value = 0, level = 0;
        if (swscanf(text, L"%d,%d,%d", &kind, &value, &level) != 3)
            return false;
        if (kind < (int)Kind::None || kind > (int)Kind::Sweeper)
            return false;
        action = { (Kind)kind, value, level };
        return true;
    }

    void LoadLayout(int heroClass)
    {
        ApplyDefaults();

        const std::wstring path = IniPath();
        if (path.empty())
            return;
        const std::wstring section = SectionName(heroClass);
        if (GetPrivateProfileIntW(section.c_str(), INI_SAVED_KEY, 0, path.c_str()) == 0)
            return;

        for (int i = 0; i < SLOT_COUNT; ++i)
        {
            wchar_t text[INI_VALUE_LENGTH] = {};
            const std::wstring key = L"S" + std::to_wstring(i);
            GetPrivateProfileStringW(section.c_str(), key.c_str(), L"", text, INI_VALUE_LENGTH, path.c_str());
            Action action;
            s_slots[i] = ParseAction(text, action) ? action : Action();
        }
    }

    void SaveLayout()
    {
        const std::wstring path = IniPath();
        if (path.empty() || Hero == nullptr)
            return;

        std::wstring folder = path.substr(0, path.size() - wcslen(INI_FILE)) + INI_FOLDER;
        CreateDirectoryW(folder.c_str(), nullptr);

        const std::wstring section = SectionName((int)Hero->Class);
        WritePrivateProfileStringW(section.c_str(), INI_SAVED_KEY, L"1", path.c_str());
        for (int i = 0; i < SLOT_COUNT; ++i)
        {
            const std::wstring key = L"S" + std::to_wstring(i);
            const std::wstring value = std::to_wstring((int)s_slots[i].kind) + L"," + std::to_wstring(s_slots[i].value)
                + L"," + std::to_wstring(s_slots[i].level);
            WritePrivateProfileStringW(section.c_str(), key.c_str(), value.c_str(), path.c_str());
        }
    }

    void DrinkByItself()
    {
        const DWORD now = timeGetTime();
        if (now - s_lastDrink < DRINK_INTERVAL_MS)
            return;

        for (int slot = 0; slot < SLOT_COUNT; ++slot)
        {
            if (!s_drinking[slot])
                continue;

            const Outcome outcome = Drink(s_slots[slot]);
            if (outcome == Outcome::Drank)
            {
                s_lastDrink = now;
                return;
            }
            if (outcome == Outcome::Empty)
            {
                s_drinking[slot] = false;
                Say(L"Poteo automatico apagado: ya no quedan pociones.");
            }
        }
    }

    // The type to draw in 3D for a slot with a potion, or -1 when nothing should be drawn.
    int TypeToDraw(const Action& action)
    {
        if (action.kind == Kind::AutoPotion)
        {
            for (Category category : AUTO_ORDER)
            {
                const int index = FindInBag(category);
                if (index != -1)
                    return g_pMyInventory->FindItem(index)->Type;
            }
            return -1;
        }

        const Category category = CategoryOf(action.value);
        if (category == Category::None)
            return action.value;
        const int index = FindInBag(category);
        return index != -1 ? g_pMyInventory->FindItem(index)->Type : action.value;
    }
}

// The layout of the hero's class is read before anything reads or changes a slot (otherwise the first change would save the empty defaults over it).
void EnsureLayout()
{
    if (g_MobaLevel <= 0 || Hero == nullptr)
        return;
    const int heroClass = (int)Hero->Class;
    if (heroClass != s_loadedClass)
    {
        s_loadedClass = heroClass;   // first: LoadLayout must not come back here
        LoadLayout(heroClass);
    }
}

Rect SlotRect(int slot)
{
    if (!IsSide(slot))
        return { NUMBERED_X0 + NUMBERED_STEP * slot, NUMBERED_ROW_Y, SLOT_WIDTH, SLOT_HEIGHT };

    return { SIDE_X0 + SIDE_STEP * (slot - NUMBERED_COUNT), SIDE_ROW_Y, SLOT_WIDTH, SLOT_HEIGHT };
}

int SlotAt()
{
    for (int slot = 0; slot < SLOT_COUNT; ++slot)
    {
        const Rect r = SlotRect(slot);
        if (SEASON3B::CheckMouseIn(r.x, r.y, r.width, r.height))
            return slot;
    }
    return NO_SLOT;
}

const wchar_t* KeyLabel(int slot)
{
    return (slot >= 0 && slot < SLOT_COUNT) ? LABELS[slot] : L"";
}

int KeyOf(int slot)
{
    if (slot < 0 || slot >= SLOT_COUNT)
        return 0;
    return IsSide(slot) ? SIDE_KEYS[slot - NUMBERED_COUNT] : '1' + slot;
}

int SideSlotPressed()
{
    if (SEASON3B::IsRepeat(VK_CONTROL) || SEASON3B::IsRepeat(VK_SHIFT) || SEASON3B::IsRepeat(VK_MENU))
        return NO_SLOT;

    for (int side = 0; side < SIDE_COUNT; ++side)
    {
        if (SEASON3B::IsPress(SIDE_KEYS[side]))
            return NUMBERED_COUNT + side;
    }
    return NO_SLOT;
}

const Action& Stored(int slot)
{
    EnsureLayout();
    static const Action none;
    return (slot >= 0 && slot < SLOT_COUNT) ? s_slots[slot] : none;
}

void SetStored(int slot, const Action& action)
{
    EnsureLayout();
    if (slot < 0 || slot >= SLOT_COUNT || s_slots[slot] == action)
        return;

    s_slots[slot] = action;
    s_drinking[slot] = false;
    SaveLayout();
}

bool CanHoldItem(int itemType)
{
    return SEASON3B::CNewUIMyInventory::CanRegisterItemHotKey(itemType);
}

void Use(int slot)
{
    if (slot < 0 || slot >= SLOT_COUNT)
        return;

    const Action& action = s_slots[slot];
    switch (action.kind)
    {
    case Kind::Ward:
        SendMobaVisionAction(WARD_ACTION);
        break;
    case Kind::Sweeper:
        SendMobaVisionAction(SWEEPER_ACTION);
        break;
    case Kind::AutoPotion:
    case Kind::Item:
        if (IsDrinkable(action))
            ToggleDrinking(slot);
        else
            UseOnce(action);
        break;
    default:
        break;
    }
}

bool IsAutoDrinking(int slot)
{
    return slot >= 0 && slot < SLOT_COUNT && s_drinking[slot];
}

namespace
{
    bool s_presetLoaded = false;
    Preset s_preset = Preset::Moba;

    void SavePreset()
    {
        const std::wstring path = IniPath();
        if (path.empty())
            return;
        std::wstring folder = path.substr(0, path.size() - wcslen(INI_FILE)) + INI_FOLDER;
        CreateDirectoryW(folder.c_str(), nullptr);
        WritePrivateProfileStringW(INI_OPTIONS_SECTION, INI_PRESET_KEY, s_preset == Preset::Classic ? PRESET_CLASSIC_TEXT : PRESET_MOBA_TEXT, path.c_str());
    }
}

Preset CurrentPreset()
{
    if (!s_presetLoaded)
    {
        s_presetLoaded = true;
        const std::wstring path = IniPath();
        if (!path.empty())
        {
            wchar_t text[INI_VALUE_LENGTH] = {};
            GetPrivateProfileStringW(INI_OPTIONS_SECTION, INI_PRESET_KEY, PRESET_MOBA_TEXT, text, INI_VALUE_LENGTH, path.c_str());
            s_preset = _wcsicmp(text, PRESET_CLASSIC_TEXT) == 0 ? Preset::Classic : Preset::Moba;
        }
    }
    return s_preset;
}

bool HandleKeysCommand(const wchar_t* text)
{
    constexpr const wchar_t* COMMAND = L"/teclas";
    const size_t length = wcslen(COMMAND);
    if (text == nullptr || _wcsnicmp(text, COMMAND, length) != 0 || (text[length] != L'\0' && text[length] != L' '))
        return false;

    const wchar_t* argument = text + length;
    while (*argument == L' ')
        ++argument;

    if (*argument == L'\0')
    {
        Say(CurrentPreset() == Preset::Moba
            ? L"Teclas: modo MOBA (skills de ataque en Q W E R, buffs en 1-9). Para el modo clasico escribe /teclas clasico."
            : L"Teclas: modo clasico (todos los skills en 1-9). Para el modo MOBA escribe /teclas moba.");
        return true;
    }

    Preset wanted;
    if (_wcsicmp(argument, L"moba") == 0)
        wanted = Preset::Moba;
    else if (_wcsicmp(argument, L"clasico") == 0 || _wcsicmp(argument, L"classic") == 0)
        wanted = Preset::Classic;
    else
    {
        Say(L"Uso: /teclas moba   o   /teclas clasico");
        return true;
    }

    CurrentPreset();
    s_preset = wanted;
    SavePreset();
    if (g_MobaLevel > 0 && g_pSkillList != nullptr)
        g_pSkillList->ResetMobaBarSkills();
    Say(wanted == Preset::Moba ? L"Modo MOBA: skills de ataque en Q W E R, buffs en 1-9." : L"Modo clasico: todos los skills en 1-9.");
    return true;
}

void Update()
{
    UpdateChatPosition();
    if (g_MobaLevel <= 0 || Hero == nullptr || CharacterAttribute == nullptr)
        return;

    EnsureLayout();
    DrinkByItself();
}

void RenderIcon(int slot)
{
    const Rect r = SlotRect(slot);
    switch (Stored(slot).kind)
    {
    case Kind::Ward:
        UI::Moba::VisionSlots::RenderWard(r.x, r.y, r.width, r.height);
        break;
    case Kind::Sweeper:
        UI::Moba::VisionSlots::RenderSweeper(r.x, r.y, r.width, r.height);
        break;
    default:
        break;
    }
}

void RenderKeys()
{
    g_pRenderText->SetFont(g_hFontBold);
    g_pRenderText->SetBgColor(0, 0, 0, 0);
    g_pRenderText->SetTextColor(KEY_COLOR_R, KEY_COLOR_G, KEY_COLOR_B, TEXT_ALPHA);
    for (int slot = 0; slot < SLOT_COUNT; ++slot)
    {
        const Rect r = SlotRect(slot);
        g_pRenderText->RenderText((int)(r.x + KEY_LABEL_INSET_X), (int)(r.y + KEY_LABEL_INSET_Y), LABELS[slot], 0, 0, RT3_SORT_LEFT);
    }
    g_pRenderText->SetTextColor(255, 255, 255, TEXT_ALPHA);
}

void Render3D()
{
    for (int slot = 0; slot < SLOT_COUNT; ++slot)
    {
        const Action& action = s_slots[slot];
        if (action.kind != Kind::Item && action.kind != Kind::AutoPotion)
            continue;

        const int type = TypeToDraw(action);
        if (type < 0)
            continue;

        const Rect r = SlotRect(slot);
        RenderItem3D(r.x + ITEM_INSET_X, r.y + ITEM_INSET_Y, ITEM_SIZE, ITEM_SIZE, type, action.level, 0, 0);
    }
}

void RenderCounts()
{
    glColor4f(1.f, 1.f, 1.f, 1.f);
    for (int slot = 0; slot < SLOT_COUNT; ++slot)
    {
        const Action& action = s_slots[slot];
        if (action.kind != Kind::Item && action.kind != Kind::AutoPotion)
            continue;

        const Rect r = SlotRect(slot);
        const int count = CountForSlot(action);
        if (count > 0)
            glColor3f(1.f, 1.f, 1.f);
        else
            glColor3f(1.f, 0.35f, 0.3f);
        SEASON3B::RenderNumber(r.x + r.width - COUNT_RIGHT_INSET, r.y + r.height - COUNT_BOTTOM_INSET, count);
        glColor3f(1.f, 1.f, 1.f);

        if (action.kind != Kind::AutoPotion && !s_drinking[slot])
            continue;

        g_pRenderText->SetFont(g_hFontBold);
        g_pRenderText->SetBgColor(0, 0, 0, 0);
        g_pRenderText->SetTextColor(AUTO_COLOR_R, AUTO_COLOR_G, AUTO_COLOR_B, TEXT_ALPHA);
        g_pRenderText->RenderText((int)(r.x + KEY_LABEL_INSET_X), (int)(r.y + r.height - AUTO_LABEL_INSET_Y),
            s_drinking[slot] ? L"ON" : L"auto", 0, 0, RT3_SORT_LEFT);
        g_pRenderText->SetTextColor(255, 255, 255, TEXT_ALPHA);
    }
}

namespace
{
    // --- Life and shield bars: one metal frame (the art of the slots, cut in nine pieces) with the two bars inside and a metal strip between them ---
    constexpr float FRAME_X = 312.f;              // right after the nine slots of each row
    constexpr float FRAME_WIDTH = 160.f;
    constexpr float FRAME_HEIGHT = 38.f;
    constexpr float FRAME_INSET = 4.f;            // the metal border of the frame
    constexpr float BAR_HEIGHT = 13.f;
    constexpr float DIVIDER_HEIGHT = 4.f;
    constexpr float DIVIDER_ART_HEIGHT = 3.f;
    constexpr float BAR_TEXT_INSET_Y = 1.f;
    constexpr float BAR_SHADE = 0.6f;             // the lower part of a bar is darker than its top
    constexpr float BAR_SHEEN_ALPHA = 0.3f;
    constexpr float SLOT_ART_WIDTH = 32.f;        // IMAGE_SKILLBOX in texels
    constexpr float SLOT_ART_HEIGHT = 38.f;
    constexpr float SLOT_ART_CORNER = 6.f;

    struct Vitals
    {
        int life, lifeMax, shield, shieldMax;
    };

    Vitals ReadVitals()
    {
        const bool master = gCharacterManager.IsMasterLevel(Hero->Class) == true;
        Vitals v;
        v.lifeMax = master ? (int)Master_Level_Data.wMaxLife : (int)CharacterAttribute->LifeMax;
        v.shieldMax = master ? (int)Master_Level_Data.wMaxShield : (int)CharacterAttribute->ShieldMax;
        v.life = std::max(0, std::min((int)CharacterAttribute->Life, v.lifeMax));
        v.shield = std::max(0, std::min((int)CharacterAttribute->Shield, v.shieldMax));
        return v;
    }

    // A piece of the slot art (in texels) drawn into a rectangle of the screen.
    void DrawArt(float sx, float sy, float sw, float sh, float x, float y, float w, float h)
    {
        SEASON3B::RenderImageStretch(SEASON3B::CNewUISkillList::IMAGE_SKILLBOX, x, y, w, h, sx, sy, sw, sh);
    }

    // The frame of a slot at any size: the four corners as they are, the edges and the centre stretched.
    void DrawFrame(float x, float y, float w, float h)
    {
        const float c = SLOT_ART_CORNER;
        const float mw = SLOT_ART_WIDTH - 2.f * c;
        const float mh = SLOT_ART_HEIGHT - 2.f * c;
        DrawArt(c, c, mw, mh, x + c, y + c, w - 2.f * c, h - 2.f * c);
        DrawArt(c, 0.f, mw, c, x + c, y, w - 2.f * c, c);
        DrawArt(c, SLOT_ART_HEIGHT - c, mw, c, x + c, y + h - c, w - 2.f * c, c);
        DrawArt(0.f, c, c, mh, x, y + c, c, h - 2.f * c);
        DrawArt(SLOT_ART_WIDTH - c, c, c, mh, x + w - c, y + c, c, h - 2.f * c);
        DrawArt(0.f, 0.f, c, c, x, y, c, c);
        DrawArt(SLOT_ART_WIDTH - c, 0.f, c, c, x + w - c, y, c, c);
        DrawArt(0.f, SLOT_ART_HEIGHT - c, c, c, x, y + h - c, c, c);
        DrawArt(SLOT_ART_WIDTH - c, SLOT_ART_HEIGHT - c, c, c, x + w - c, y + h - c, c, c);
    }

    void DrawBar(float y, int value, int maximum, float r, float g, float b, const wchar_t* label)
    {
        const float x = FRAME_X + FRAME_INSET;
        const float w = FRAME_WIDTH - 2.f * FRAME_INSET;
        const float fraction = maximum > 0 ? std::min(1.f, (float)value / (float)maximum) : 0.f;

        glColor4f(0.f, 0.f, 0.f, 1.f);
        RenderColor(x, y, w, BAR_HEIGHT);
        glColor4f(0.12f, 0.12f, 0.12f, 1.f);
        RenderColor(x + 1.f, y + 1.f, w - 2.f, BAR_HEIGHT - 2.f);
        if (fraction > 0.f)
        {
            const float filled = (w - 2.f) * fraction;
            glColor4f(r * BAR_SHADE, g * BAR_SHADE, b * BAR_SHADE, 1.f);
            RenderColor(x + 1.f, y + 1.f, filled, BAR_HEIGHT - 2.f);
            glColor4f(r, g, b, 1.f);
            RenderColor(x + 1.f, y + 1.f, filled, (BAR_HEIGHT - 2.f) * 0.5f);
            glColor4f(1.f, 1.f, 1.f, BAR_SHEEN_ALPHA);
            RenderColor(x + 1.f, y + 1.f, filled, 1.f);
        }
        glColor3f(1.f, 1.f, 1.f);
        EndRenderColor();

        wchar_t text[48];
        swprintf(text, 48, L"%ls %d/%d", label, value, maximum);
        const int left = (int)x;
        const int boxWidth = (int)w;
        const int ty = (int)(y + BAR_TEXT_INSET_Y);
        g_pRenderText->SetFont(g_hFontBold);
        g_pRenderText->SetBgColor(0, 0, 0, 0);
        g_pRenderText->SetTextColor(0, 0, 0, TEXT_ALPHA);
        g_pRenderText->RenderText(left + 1, ty + 1, text, boxWidth, 0, RT3_SORT_CENTER);
        g_pRenderText->SetTextColor(255, 255, 255, TEXT_ALPHA);
        g_pRenderText->RenderText(left, ty, text, boxWidth, 0, RT3_SORT_CENTER);
    }

    // --- The chat sits above the new top row of side slots ---
    constexpr int CHAT_LOG_Y = 480 - 50 - 47;      // where NewUISystem creates the chat
    constexpr int CHAT_INPUT_Y = 480 - 51 - 47;
    constexpr int CHAT_RAISE = 46;
    bool s_chatRaised = false;
}

int ChatShift()
{
    return g_MobaLevel > 0 ? CHAT_RAISE : 0;
}

void UpdateChatPosition()
{
    const bool want = g_MobaLevel > 0;
    if (want == s_chatRaised || g_pChatListBox == nullptr || g_pChatInputBox == nullptr)
        return;

    s_chatRaised = want;
    g_pChatListBox->SetPosition(0, CHAT_LOG_Y - ChatShift());
    g_pChatInputBox->SetWndPos(0, CHAT_INPUT_Y - ChatShift());
}

namespace
{
    // One frame with two bars: the top one and the lower one.
    void DrawBarBox(float frameY, int topValue, int topMax, const float topColor[3], const wchar_t* topLabel,
        int lowerValue, int lowerMax, const float lowerColor[3], const wchar_t* lowerLabel)
    {
        DrawFrame(FRAME_X, frameY, FRAME_WIDTH, FRAME_HEIGHT);

        const float top = frameY + FRAME_INSET;
        const float lower = top + BAR_HEIGHT + DIVIDER_HEIGHT;
        DrawBar(top, topValue, topMax, topColor[0], topColor[1], topColor[2], topLabel);
        DrawBar(lower, lowerValue, lowerMax, lowerColor[0], lowerColor[1], lowerColor[2], lowerLabel);

        // The strip of metal between the two bars (the top edge of the slot art).
        DrawArt(SLOT_ART_CORNER, 0.f, SLOT_ART_WIDTH - 2.f * SLOT_ART_CORNER, DIVIDER_ART_HEIGHT,
            FRAME_X + FRAME_INSET - 1.f, top + BAR_HEIGHT + (DIVIDER_HEIGHT - DIVIDER_ART_HEIGHT) * 0.5f,
            FRAME_WIDTH - 2.f * FRAME_INSET + 2.f, DIVIDER_ART_HEIGHT);
    }

    constexpr float SHIELD_COLOR[3] = { 0.9f, 0.75f, 0.2f };
    constexpr float LIFE_COLOR[3] = { 0.85f, 0.12f, 0.12f };
    constexpr float POISON_COLOR[3] = { 0.25f, 0.75f, 0.25f };
    constexpr float AG_COLOR[3] = { 0.65f, 0.3f, 0.85f };
    constexpr float MANA_COLOR[3] = { 0.2f, 0.4f, 0.95f };
}

// Upper row, after the nine numbered slots: shield on top, life below.
void RenderVitalBars()
{
    const Vitals v = ReadVitals();
    const bool poisoned = g_isCharacterBuff((&Hero->Object), eDeBuff_Poison);
    DrawBarBox(NUMBERED_ROW_Y, v.shield, v.shieldMax, SHIELD_COLOR, L"SD", v.life, v.lifeMax, poisoned ? POISON_COLOR : LIFE_COLOR, L"HP");
}

// Lower row, after the nine letter slots: AG on top, mana below.
void RenderResourceBars()
{
    const bool master = gCharacterManager.IsMasterLevel(Hero->Class) == true;
    const int manaMax = master ? (int)Master_Level_Data.wMaxMana : (int)CharacterAttribute->ManaMax;
    const int agMax = master ? (int)Master_Level_Data.wMaxBP : (int)CharacterAttribute->SkillManaMax;
    const int mana = std::max(0, std::min((int)CharacterAttribute->Mana, manaMax));
    const int ag = std::max(0, std::min((int)CharacterAttribute->SkillMana, agMax));
    DrawBarBox(SIDE_ROW_Y, ag, agMax, AG_COLOR, L"AG", mana, manaMax, MANA_COLOR, L"MP");
}

}
