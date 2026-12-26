#pragma once

// MU normal: skills don't ask for energy, neither to learn them nor to use them. The server sends C1 05 D5 47 01
// when a character enters the world.
namespace World::MuNormal::SkillEnergy
{
    // Handles the packet C1 05 D5 47.
    void Receive(const unsigned char* ReceiveBuffer);

    // Whether skills don't ask for energy on this server.
    bool IsWaived();

    // Whether this item is an orb or a scroll which teaches a skill, and therefore doesn't ask for energy.
    bool IsWaivedForItem(int itemType);

    // The client side cooldown of a skill, in milliseconds. In MU normal, Dragon Slasher and Phoenix Shot have none;
    // the MOBA keeps the one of the data files.
    int GetSkillDelay(int skillType);
}
