#include "stdafx.h"
#include "World/MuNormal/SkillEnergy.h"

#include "GameLogic/Skills/SkillManager.h"

namespace World::MuNormal::SkillEnergy
{

namespace
{
    constexpr int PACKET_LENGTH = 5;
    bool s_waived = false;
}

void Receive(const unsigned char* ReceiveBuffer)
{
    if (ReceiveBuffer[1] < PACKET_LENGTH)
        return;

    s_waived = (ReceiveBuffer[4] & 1) != 0;
    gSkillManager.InvalidateSkillAttributeRequirementsCache();
}

bool IsWaived()
{
    return s_waived;
}

bool IsWaivedForItem(int itemType)
{
    if (!s_waived)
        return false;

    const int group = itemType / MAX_ITEM_INDEX;
    const int number = itemType % MAX_ITEM_INDEX;
    const bool isOrb = group == ITEM_WING / MAX_ITEM_INDEX
        && ((number >= 7 && number <= 14) || (number >= 16 && number <= 19) || (number >= 21 && number <= 24)
            || number == 35 || (number >= 44 && number <= 48));
    return isOrb || group == ITEM_ETC / MAX_ITEM_INDEX;
}

}
