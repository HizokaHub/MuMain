#include "stdafx.h"
#include "Render/Effects/EffectBudget.h"

namespace Render::Effects::Budget
{

namespace
{
    // Effects are only created by the main thread.
    int s_decorationDepth = 0;
    bool s_reservationEnabled = true;
}

DecorationScope::DecorationScope(bool decoration)
    : m_decoration(decoration)
{
    if (m_decoration)
        ++s_decorationDepth;
}

DecorationScope::~DecorationScope()
{
    if (m_decoration)
        --s_decorationDepth;
}

bool CreatingDecoration()
{
    return s_decorationDepth > 0;
}

int SlotLimit(int capacity, int decorationPercent)
{
    if (!s_reservationEnabled || !CreatingDecoration())
        return capacity;
    return capacity * decorationPercent / 100;
}

void SetReservationEnabled(bool enabled)
{
    s_reservationEnabled = enabled;
}

}
