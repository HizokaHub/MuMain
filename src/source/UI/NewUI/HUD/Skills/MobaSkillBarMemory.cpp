#include "stdafx.h"
#include "UI/NewUI/HUD/Skills/MobaSkillBarMemory.h"

#include <algorithm>
#include <iterator>

namespace
{
    constexpr int EmptySlot = -1;
}

namespace UI::Skills
{
    void MobaSkillBarMemory::Sync(int (&positions)[SlotCount], const ActionSkillType (&skills)[MAX_SKILLS])
    {
        const bool isEmpty = std::all_of(std::begin(positions), std::end(positions), [](int position) { return position == EmptySlot; });
        if (isEmpty)
        {
            Restore(positions, skills);
            return;
        }

        Remember(positions, skills);
    }

    void MobaSkillBarMemory::Forget()
    {
        std::fill(std::begin(m_skills), std::end(m_skills), AT_SKILL_UNDEFINED);
    }

    void MobaSkillBarMemory::Remember(const int (&positions)[SlotCount], const ActionSkillType (&skills)[MAX_SKILLS])
    {
        for (int slot = 0; slot < SlotCount; ++slot)
        {
            const int position = positions[slot];
            if (position == EmptySlot)
            {
                m_skills[slot] = AT_SKILL_UNDEFINED;
                continue;
            }

            // A position whose skill is gone for the moment keeps what was remembered.
            if (position >= 0 && position < MAX_SKILLS && skills[position] != AT_SKILL_UNDEFINED)
            {
                m_skills[slot] = skills[position];
            }
        }
    }

    void MobaSkillBarMemory::Restore(int (&positions)[SlotCount], const ActionSkillType (&skills)[MAX_SKILLS]) const
    {
        int restored[SlotCount];
        for (int slot = 0; slot < SlotCount; ++slot)
        {
            restored[slot] = EmptySlot;
            if (m_skills[slot] == AT_SKILL_UNDEFINED)
            {
                continue;
            }

            const auto found = std::find(std::begin(skills), std::end(skills), m_skills[slot]);
            if (found == std::end(skills))
            {
                return;
            }

            restored[slot] = static_cast<int>(std::distance(std::begin(skills), found));
        }

        std::copy(std::begin(restored), std::end(restored), std::begin(positions));
    }
}
