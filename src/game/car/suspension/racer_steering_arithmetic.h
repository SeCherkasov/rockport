#pragma once
#include "game/car/suspension/racer_steering_frames.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/geometry/legacy_geometry.h"
#include <cmath>
#include <bit>
namespace nfs::car::racer_detail {
inline constexpr float sharedFloatZero = 0.0f;
inline constexpr float sharedUnitAndBaseInterface = 1.0f;
inline constexpr float sharedGeneralHalf = .5f;
inline constexpr float sharedFloatQuarter = .25f;
inline constexpr float sharedFloatThreeQuarters = .75f;
inline constexpr float sharedFloat0p2 = .2f;
inline constexpr float sharedFloat0p3 = .3f;
inline constexpr float sharedFloat0p8 = .8f;
inline constexpr float earlySharedFloat0p05 = .05f;
inline constexpr float earlySharedFloatOneEighth = .125f;
inline constexpr float sharedDegreesPerTurn = 360.0f;
inline constexpr float sharedTurnsPerDegree = .0027777778f;
inline constexpr float sharedFullTurnRadians = 6.2831855f;
inline constexpr float sharedMilesPerHourPerMetrePerSecond = 2.23699f;
inline constexpr float rdata_008AAD30 = 180.0f;
inline constexpr float rdata_008A0DBC = 45.0f;
inline constexpr float rdata_008AB694 = -45.0f;
inline constexpr float rdata_008AADE8 = 60.0f;
inline constexpr float rdata_008AB244 = -.125f;
inline constexpr float rdata_008AACEC = 2.5f;
inline constexpr float rdata_008AAC84 = 10.0f;
inline constexpr float rdata_008AB240 = .018798204f;
template <class T> T& TableOf(void* object) { return **reinterpret_cast<T* volatile*>(object); }
template <class Real> inline void Ordered(Real& value) { asm volatile("" : "+x"(value)::"memory"); }
template <class Real> void Publish(volatile float& home, Real value) { home = value; }
template <class Real> void PublishKeep(volatile float& home, Real& value) {
    home = value;
    Ordered(value);
}
inline math::Calculation Loaded(const volatile float& cell) {
    const volatile math::Calculation value = cell;
    return value;
}
inline unsigned AbsoluteKey(const volatile float& value) {
    volatile float key = std::fabs(Loaded(value));
    return std::bit_cast<unsigned>(float(key));
}
inline math::Calculation AbsoluteWide(const volatile float& value) { return std::fabs(Loaded(value)); }
inline math::Calculation SampleGraph(RacerSteeringContext& self, RacerSteeringGraph graph, unsigned key) {
    return self.graphs[unsigned(graph)]->Sample(std::bit_cast<float>(key));
}
math::Calculation ShapedOffset(const RacerSteeringContext&, float, float, float, float, float);
using Word = unsigned __attribute__((may_alias));
} // namespace nfs::car::racer_detail
