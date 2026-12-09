#include "stdafx.h"
#include "Render/Effects/ReducedEquipment.h"

#include "Engine/Object/ZzzCharacter.h"
#include "Render/Effects/CrowdMode.h"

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
    if (SceneFlag != MAIN_SCENE || character == Hero)
        return;

    // The option caps everybody; the crowd mode also takes away the excellent glow of the ones it reduces.
    const CrowdMode::Tier tier = CrowdMode::TierOf(character);
    const bool crowded = tier != CrowdMode::Tier::Full;
    if (!s_enabled && !crowded)
        return;

    m_character = character;
    m_crowded = crowded;
    if (crowded)
        CrowdMode::SetCurrent(tier);

    for (int slot = 0; slot < SLOT_COUNT; ++slot)
    {
        PART_t& part = Slot(*character, slot);
        m_levels[slot] = part.Level;
        m_excellent[slot] = part.ExcellentFlags;
        part.Level = std::min(part.Level, MAX_SHOWN_LEVEL);
        if (crowded)
            part.ExcellentFlags = 0;
    }
}

ScopedLevelCap::~ScopedLevelCap()
{
    if (m_character == nullptr)
        return;

    for (int slot = 0; slot < SLOT_COUNT; ++slot)
    {
        PART_t& part = Slot(*m_character, slot);
        part.Level = static_cast<BYTE>(m_levels[slot]);
        part.ExcellentFlags = static_cast<BYTE>(m_excellent[slot]);
    }
    if (m_crowded)
        CrowdMode::SetCurrent(CrowdMode::Tier::Full);
}

}
