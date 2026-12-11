#pragma once

namespace UI::Skills
{
    // Remembers the champion's skill bar by skill number, so the player gets its own bar back after a reconnect.
    // The bar holds positions of CharacterAttribute->Skill[], and the client empties it when it enters the world again.
    class MobaSkillBarMemory
    {
    public:
        static constexpr int SlotCount = 10;    // keys 0 to 9

        // While the bar has skills they are remembered; while it is empty they are put back.
        void Sync(int (&positions)[SlotCount], const ActionSkillType (&skills)[MAX_SKILLS]);

        // Forgets the remembered bar (the player changed the key preset: the next bar is filled from scratch).
        void Forget();

    private:
        void Remember(const int (&positions)[SlotCount], const ActionSkillType (&skills)[MAX_SKILLS]);

        // Leaves the bar empty unless every remembered skill is in the list: the list may still be on its way,
        // or this may be another champion.
        void Restore(int (&positions)[SlotCount], const ActionSkillType (&skills)[MAX_SKILLS]) const;

        ActionSkillType m_skills[SlotCount]{};
    };
}
