#pragma once

class CHARACTER;

// Option "reduced effects": the equipment of the other players is drawn as +13 at most. Only the picture changes: the +15
// pieces attached to the armor, their lights and the extras of a +15 set are not drawn. The own character is never touched.
namespace Render::Effects::ReducedEquipment
{
    void SetEnabled(bool enabled);
    bool Enabled();

    // While alive, the item levels of the character are capped; they come back when it goes out of scope.
    class ScopedLevelCap
    {
    public:
        explicit ScopedLevelCap(CHARACTER* character);
        ~ScopedLevelCap();
        ScopedLevelCap(const ScopedLevelCap&) = delete;
        ScopedLevelCap& operator=(const ScopedLevelCap&) = delete;

    private:
        static constexpr int SLOT_COUNT = 8;    // both hands and the six body parts

        CHARACTER* m_character = nullptr;
        int m_levels[SLOT_COUNT] = {};
    };
}
