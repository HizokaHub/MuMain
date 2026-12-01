#include "stdafx.h"
#include "Render/Models/ZzzBMD.h"
#include "Engine/Object/ZzzObject.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Character/CharacterManager.h"
#include "Network/Server/WSclient.h"
#include "MobaSkillPace.h"

namespace World::Moba::SkillPace
{
    namespace
    {
        // The shortest a cast takes: five casts take five seconds (user decision, 2026-12-01; MobaCastPace on the server has the same time, which the bots keep too).
        constexpr double MinimumCastMs = 1000.0;

        // Rageful Blow plays at a fixed speed (11 keys at 0.38), whatever the attack speed.
        constexpr double RagefulBlowCastMs = 1160.0;

        // The frames per second the play speeds of the client are written for.
        constexpr double AnimationFramesPerSecond = 25.0;

        constexpr double MillisecondsPerSecond = 1000.0;

        // The poses of the attacks of the family which can end before the minimum time.
        constexpr int StretchedPoses[] =
        {
            PLAYER_ATTACK_SKILL_SWORD1, PLAYER_ATTACK_SKILL_SWORD2, PLAYER_ATTACK_SKILL_SWORD3, PLAYER_ATTACK_SKILL_SWORD4,
            PLAYER_ATTACK_SKILL_SWORD5, PLAYER_ATTACK_SKILL_WHEEL, PLAYER_ATTACK_DEATHSTAB, PLAYER_FENRIR_ATTACK_MAGIC,
        };

        // A cast of the same skill within this time after the pose of the last one is a repeat (the button is held).
        constexpr double RepeatSlackMs = 600.0;

        int s_lastSkill = 0;
        double s_sentAt = 0.0;
        double s_busyUntil = 0.0;

        // The time a cast of an attack of the family takes, 0 for any other skill (buffs, the teleport scroll...).
        double CastMsOf(int skill)
        {
            switch (skill)
            {
            case AT_SKILL_FALLING_SLASH:
            case AT_SKILL_LUNGE:
            case AT_SKILL_UPPERCUT:
            case AT_SKILL_CYCLONE:
            case AT_SKILL_SLASH:
            case AT_SKILL_TWISTING_SLASH:
            case AT_SKILL_DEATHSTAB:
            case AT_SKILL_RUSH_MOBA:
                return MinimumCastMs;
            case AT_SKILL_RAGEFUL_BLOW:
                return RagefulBlowCastMs;
            default:
                return 0.0;
            }
        }

        bool IsPacedHero()
        {
            return g_MobaLevel > 0 && Hero != nullptr && gCharacterManager.GetBaseClass(Hero->Class) == CLASS_KNIGHT;
        }
    }

    void StretchPoses()
    {
        if (!IsPacedHero())
            return;

        for (const int pose : StretchedPoses)
        {
            auto& action = Models[MODEL_PLAYER].Actions[pose];
            const double slowest = action.NumAnimationKeys * MillisecondsPerSecond / (MinimumCastMs * AnimationFramesPerSecond);
            if (slowest > 0.0 && action.PlaySpeed > slowest)
                action.PlaySpeed = static_cast<float>(slowest);
        }
    }

    bool IsBusy(int skill)
    {
        // Only the same attack waits: another one follows at once, so the combo keeps the pace of the poses. The last check frees the attacks if the world clock starts over.
        return IsPacedHero() && skill == s_lastSkill && CastMsOf(skill) > 0.0 && WorldTime < s_busyUntil && WorldTime >= s_sentAt;
    }

    void OnCastSent(int skill)
    {
        const double castMs = CastMsOf(skill);
        if (!IsPacedHero() || castMs <= 0.0)
            return;

        // The champion never casts through the local code which refreshes the play speeds, so they would keep the speed of the moment of the login.
        // Only a repeated cast gets the stretched pose; a different attack (the steps of the combo) plays at its natural speed.
        const bool repeated = skill == s_lastSkill && WorldTime >= s_sentAt && WorldTime - s_sentAt <= castMs + RepeatSlackMs;
        SetAttackSpeed();
        if (repeated)
            StretchPoses();

        s_lastSkill = skill;
        s_sentAt = WorldTime;
        s_busyUntil = WorldTime + castMs;
    }
}
