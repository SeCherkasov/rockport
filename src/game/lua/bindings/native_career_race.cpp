#include "game/lua/bindings/native_career_race.h"
#include "game/math/calculation.h"
namespace nfs::lua {
// 6054A0 -> 73C970. Unordered selects the upper clamp, then clears override.
unsigned SetCareerRainChance(float value, const CareerRaceSource& source) {
    float clamped;
    if (!(value < 1.0f)) clamped = 1.0f;
    else if (value >= 0.0f) clamped = value;
    else clamped = 0.0f;
    const unsigned bits = clamped < 0.01f ? 0xbf800000u : 0u;
    *source.rainIntensityOverride = bits;
    return bits;
}
// 605780 -> 7696B0. The three attribute queries may return different values.
bool ApplyCareerTimeOfDay(void* activity, const CareerRaceSource& source) {
    const void* const race = source.findRace(source.context, activity);
    if (!race) return false;
    volatile math::Calculation first = source.timeOfDay(source.context, race);
    if (first < 0.0f) return false;
    volatile math::Calculation second = source.timeOfDay(source.context, race);
    if (!(second >= 0.0f)) return false;
    volatile math::Calculation third = source.timeOfDay(source.context, race);
    volatile float selected = static_cast<float>(third);
    *source.skyTimeOfDay = selected;
    return false;
}
}
