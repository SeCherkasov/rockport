#include "game/input/bindings/action_readings.h"
#include "game/input/bindings/action_binding_runtime.h"
#include "game/math/precision_arithmetic.h"
#include <bit>

namespace nfs::input {
namespace {
bool HatDirection(unsigned direction, unsigned hat) {
    constexpr unsigned values[] = {0, 4500, 9000, 13500, 18000, 22500, 27000, 31500};
    if (direction >= 4) return false;
    const unsigned center = 2 * direction;
    return hat == values[center] || hat == values[(center + 7) % 8] || hat == values[center + 1];
}
}
math::Calculation EvaluateBinding(const volatile Binding& binding, const ActionDevices& devices) {
    const unsigned kind = binding.kind;
    if (kind == 1) return devices.keyDown(devices.owner, binding.dik) ? 1 : 0;
    if (kind < 2 || kind > 9) return 0;
    void* const pad = devices.pad(devices.owner, binding.deviceIndex);
    if (!pad) return 0;
    // The midpoint-axis cases hold the component across the device callback.
    const bool hold = kind >= 4 && kind <= 7;
    const unsigned held = hold ? binding.object : 0;
    const unsigned* const readings = devices.readPad(pad);
    const unsigned part = hold ? held : binding.object;
    if (kind == 3) return HatDirection(part, readings[0x220 / 4]) ? 1 : 0;
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        if (kind == 2)
            return math::IntegerFloatProduct<Real>(std::bit_cast<int>(readings[3 + part]), 1.0f / 128);
        const unsigned axis = part < 2 ? part : 2;
        const unsigned index = kind >= 8 ? 0x218 / 4 + part : (kind <= 5 ? 0 : 0x20c / 4) + axis;
        const Real delta = static_cast<Real>(32767.5 - std::bit_cast<int>(readings[index]));
        const Real value = kind == 5 || kind == 7 || kind == 9 ? -delta : delta;
        return (value > 0 ? value : Real(0)) * std::bit_cast<float>(0x38000080u);
    });
}

void PublishActionValues(const ActionBinding* actions, unsigned count, volatile float* values,
                         const ActionDevices& devices) {
    for (unsigned row = 0; row < count; ++row) {
        values[row] = 0;
        for (unsigned slot = 0; slot < 4; ++slot) {
            const volatile Binding& binding = slot < 2 ? actions[row].keyboard[slot] : actions[row].pad[slot - 2];
            if (!binding.kind) continue;
            const auto candidate = EvaluateBinding(binding, devices);
            const float current = values[row];
            values[row] = current > candidate ? current : static_cast<float>(candidate);
        }
    }
}
}
