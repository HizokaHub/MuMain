#pragma once

// MOBA: the pace of the attacks of a Blade Knight family champion, which have a limited number of casts per cooldown (see MobaCooldowns on the server).
// At a high attack speed their poses last 0.28 to 0.52 s, so holding the button spent the casts faster than the attacks could be seen, and Rageful Blow was
// even sent twice for one pose. Each cast now takes one whole pose: the quick poses are stretched to a minimum time, and the next attack waits for it.
namespace World::Moba::SkillPace
{
    // Slows the sword poses down to the minimum time of a cast. Call it after the play speeds of the player model are set.
    void StretchPoses();

    // Whether the attack of the local hero has to wait for the pose of the cast before.
    bool IsBusy(int skill);

    // Notes a cast of the local hero which was sent to the server.
    void OnCastSent(int skill);
}
