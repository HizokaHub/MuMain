#include "stdafx.h"
#include "Render/Effects/ReducedEquipment.h"

#include "Engine/Object/ZzzCharacter.h"

#include <algorithm>

extern EGameScene SceneFlag;

namespace Render::Effects::ReducedEquipment
{

namespace
{
    constexpr BYTE MAX_SHOWN_LEVEL = 13;
    constexpr int HAND_COUNT = 2;

    bool s_enabled = false;

    PART_t& Slot(CHARACTER& c, int slot)
    {
        return slot < HAND_COUNT ? c.Weapon[slot] : c.BodyPart[slot - HAND_COUNT];
    }
}

void SetEnabled(bool enabled)
{
    s_enabled = enabled;
}

bool Enabled()
{
    return s_enabled;
}

ScopedLevelCap::ScopedLevelCap(CHARACTER* character)
{
    static_assert(SLOT_COUNT == HAND_COUNT + MAX_BODYPART);
    if (!s_enabled || SceneFlag != MAIN_SCENE || character == Hero)
        return;

    m_character = character;
    for (int slot = 0; slot < SLOT_COUNT; ++slot)
    {
        BYTE& level = Slot(*character, slot).Level;
        m_levels[slot] = level;
        level = std::min(level, MAX_SHOWN_LEVEL);
    }
}

ScopedLevelCap::~ScopedLevelCap()
{
    if (m_character == nullptr)
        return;

    for (int slot = 0; slot < SLOT_COUNT; ++slot)
        Slot(*m_character, slot).Level = static_cast<BYTE>(m_levels[slot]);
}

}
