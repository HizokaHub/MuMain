#pragma once

// MOBA: Rageful Blow of a Blade Knight family champion was sent twice for one pose when the button was held (the second cast 0.2 s after the first, before the
// pose of the echo had started), which doubled its damage. The next Rageful Blow now waits for its pose. The champion also refreshes the play speeds of the
// poses on every cast: it never casts through the local code which did it, so they kept the attack speed of the moment of the login.
namespace World::Moba::SkillPace
{
    // Whether the attack of the local hero has to wait for the pose of the cast before.
    bool IsBusy(int skill);

    // Notes a cast of the local hero which was sent to the server.
    void OnCastSent(int skill);
}
