#pragma once

// The action bar of the MOBA: nine numbered slots (keys 1-9) and eight side slots (Q W E R on the bottom row, D F Y T above them).
// Any of the 17 slots can hold a skill, a potion, the ward or the sweeper. The skills of the numbered slots are kept by CNewUISkillList
// (they are positions of CharacterAttribute->Skill[]); everything else, and the skills of the side slots, is kept here.
namespace UI::Moba::BarSlots
{
    enum class Kind : unsigned char
    {
        None,
        Skill,          // side slots only: <value> is the skill number
        Item,           // <value> is the item type, <level> its level
        AutoPotion,     // the best potion the champion needs
        Ward,
        Sweeper,
    };

    struct Action
    {
        Kind kind = Kind::None;
        int value = 0;
        int level = 0;

        bool operator==(const Action& other) const { return kind == other.kind && value == other.value && level == other.level; }
    };

    constexpr int NUMBERED_COUNT = 9;
    constexpr int SIDE_COUNT = 9;
    constexpr int SLOT_COUNT = NUMBERED_COUNT + SIDE_COUNT;
    constexpr int NO_SLOT = -1;

    struct Rect
    {
        float x, y, width, height;
    };

    inline bool IsSide(int slot) { return slot >= NUMBERED_COUNT && slot < SLOT_COUNT; }

    // Where a slot is drawn, in the 640x480 reference screen.
    Rect SlotRect(int slot);

    // The slot under the mouse, or NO_SLOT.
    int SlotAt();

    // The key that works a slot ("1".."9", "Q".."H").
    const wchar_t* KeyLabel(int slot);

    // The virtual key of a slot ('1'..'9', 'Q'..'H').
    int KeyOf(int slot);

    // The side slot whose key was pressed this frame (not with Ctrl, Shift or Alt held), or NO_SLOT.
    int SideSlotPressed();

    // What is stored here; for a numbered slot only what is not a skill.
    const Action& Stored(int slot);
    void SetStored(int slot, const Action& action);

    // Whether an item can be put in a slot (potions and the like).
    bool CanHoldItem(int itemType);

    // Works a slot that does not hold a skill: drinks, toggles the automatic drinking, places the ward, uses the sweeper.
    void Use(int slot);

    // Whether the slot is drinking by itself (shown highlighted).
    bool IsAutoDrinking(int slot);

    // Every frame: loads the layout of the champion and runs the automatic drinking.
    void Update();

    // Draws the icon of the ward or the sweeper over its slot (the caller draws the box).
    void RenderIcon(int slot);

    // Draws the key of every slot (yellow, top left corner).
    void RenderKeys();

    // The potions in 3D (called with the 3D pass) and their counts (after it).
    void Render3D();
    void RenderCounts();

    // The key preset: MOBA (the attack skills of the match start on Q W E R, the buffs on the numbers) or Classic (every skill on the numbers).
    // The player's choice is kept in MobaBar.ini; MOBA is the default.
    enum class Preset { Moba, Classic };
    Preset CurrentPreset();

    // The chat command "/teclas [moba|clasico]": shows or changes the preset. Returns true when the text was this command.
    bool HandleKeysCommand(const wchar_t* text);

    // The life bar (lower half) and the shield bar (upper half) between the side slots and the first numbered slot.
    void RenderVitalBars();

    // The mana bar (lower half) and the AG bar (upper half) after the letter slots, in the same style.
    void RenderResourceBars();

    // The chat goes up over the top row of side slots while a match is on (ChatShift is how much, for the commander's view too).
    int ChatShift();
    void UpdateChatPosition();

}
