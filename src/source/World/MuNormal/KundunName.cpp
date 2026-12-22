#include "stdafx.h"
#include "World/MuNormal/KundunName.h"

#include "Engine/Object/ZzzCharacter.h"    // CharactersClient, FindCharacterIndex

namespace World::MuNormal::KundunName
{

namespace
{
    constexpr int PACKET_LENGTH = 6;
    constexpr int KEY_MASK = 0x7FFF;
}

void Receive(const unsigned char* ReceiveBuffer)
{
    if (ReceiveBuffer[1] < PACKET_LENGTH)
        return;

    const int key = ((ReceiveBuffer[4] << 8) | ReceiveBuffer[5]) & KEY_MASK;
    const int index = FindCharacterIndex(key);
    if (index == MAX_CHARACTERS_CLIENT)
        return;

    CHARACTER* c = &CharactersClient[index];
    if (c->MonsterIndex == MONSTER_ILLUSION_OF_KUNDUN_7)
        wcscpy_s(c->ID, MAX_MONSTER_NAME + 1, L"Kundun");
}

}
