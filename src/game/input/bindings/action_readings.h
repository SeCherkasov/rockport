#pragma once
#include "game/math/calculation.h"

namespace nfs::input {
struct Binding;
struct ActionBinding;
struct ActionDevices {
    void* owner;
    bool (*keyDown)(void*, unsigned);
    void* (*pad)(void*, unsigned);
    const unsigned* (*readPad)(void*);
};
math::Calculation EvaluateBinding(const volatile Binding& binding, const ActionDevices& devices);
void PublishActionValues(const ActionBinding* actions, unsigned count, volatile float* values,
                         const ActionDevices& devices);
}
