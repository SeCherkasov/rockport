#pragma once
#include "game/audio/controllers/ai_physics_sound_controller.h"
#include "game/audio/controllers/physics_sound_detail.h"
#include "game/math/scalar/integer_conversion.h"

namespace nfs::audio::aiphysicsdetail {
using namespace physicsdetail;
inline void Publish(float& target, long double value) {
    // Native FSTP32 boundaries must survive inlining between owner stages.
    asm volatile("fstps %0" : "=m"(target) : "t"(value) : "st", "memory");
}
inline long double Approach(float current, long double target, float margin) {
    const long double upper = Wide(current) + margin;
    if (target > upper) return upper;
    const long double lower = Wide(current) - margin;
    return target < lower ? lower : target;
}
inline int WrappedAdd(int value, unsigned add) {
    return __builtin_bit_cast(int, static_cast<unsigned>(value) + add);
}
}  // namespace nfs::audio::aiphysicsdetail
