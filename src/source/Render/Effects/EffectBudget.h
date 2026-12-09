#pragma once

// The effect lists have a fixed size. This keeps the decoration of the equipment (glow, set auras, pets) from filling them,
// so there is always room for the effects of the skills.
namespace Render::Effects::Budget
{
    // While one of these is alive, whatever is created is decoration.
    class DecorationScope
    {
    public:
        explicit DecorationScope(bool decoration = true);
        ~DecorationScope();
        DecorationScope(const DecorationScope&) = delete;
        DecorationScope& operator=(const DecorationScope&) = delete;

    private:
        bool m_decoration;
    };

    bool CreatingDecoration();

    // Share of a list that decoration may fill; the rest is only for skills.
    constexpr int DECORATION_PERCENT = 60;
    // The equipment is mostly sprites and the skills use few of them, so this list keeps less room apart.
    constexpr int SPRITE_DECORATION_PERCENT = 85;

    // How many slots of a list (from its start) a new object may take.
    int SlotLimit(int capacity, int decorationPercent = DECORATION_PERCENT);

    // Only for the load test: lets decoration use the whole list, as before.
    void SetReservationEnabled(bool enabled);

    // True while a character in the crowd mode's Minimal tier is drawn: its decoration (particles, sprites, joints of wings, weapons, glow) is not
    // created at all. Its models stay: only the extra effects around them go.
    bool DecorationSuppressed();

    // On by default; the load test can turn it off to compare ("efectoslejanos").
    void SetSuppressFarDecoration(bool enabled);
}
