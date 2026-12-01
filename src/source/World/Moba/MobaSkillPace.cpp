#include "stdafx.h"
#include "Engine/Object/ZzzObject.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Character/CharacterManager.h"
#include "Network/Server/WSclient.h"
#include "MobaSkillPace.h"

namespace World::Moba::SkillPace
{
    namespace
    {
        // Rageful Blow plays at a fixed speed (11 keys at 0.38), whatever the attack speed; MobaCastPace on the server has the same time, which the bots keep too.
        constexpr double RagefulBlowCastMs = 1160.0;

        double s_busyUntil = 0.0;
        double s_sentAt = 0.0;

        bool IsKnightHero()
        {
            return g_MobaLevel > 0 && Hero != nullptr && gCharacterManager.GetBaseClass(Hero->Class) == CLASS_KNIGHT;
        }
    }

    bool IsBusy(int skill)
    {
        // The last check frees the attacks if the world clock starts over.
        return IsKnightHero() && skill == AT_SKILL_RAGEFUL_BLOW && WorldTime < s_busyUntil && WorldTime >= s_sentAt;
    }

    void OnCastSent(int skill)
    {
        if (!IsKnightHero())
            return;

        SetAttackSpeed();
        if (skill == AT_SKILL_RAGEFUL_BLOW)
        {
            s_sentAt = WorldTime;
            s_busyUntil = WorldTime + RagefulBlowCastMs;
        }
    }
}
