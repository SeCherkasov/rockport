#include "game/sim/random.h"
#if defined(__i386__)
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/runtime/exit_registry.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"
#endif
#include <bit>

namespace nfs::sim {
#if defined(__i386__)
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
}
#endif

SimulationRandom* SimulationRandom::Initialize(void* storage) {
    auto* const stream = static_cast<SimulationRandom*>(storage);
    static_cast<volatile SimulationRandom*>(stream)->multiplier = 0x075bcd15u;
    return stream;
}

SimulationRandom& SimulationRandom::Shared() {
#if defined(__x86_64__)
    static SimulationRandom stream{0u, 0u, 0x075bcd15u, 0u};
    return stream;
#else
    auto* const stream = reinterpret_cast<SimulationRandom*>(NFS_AT(bss_00988F0C));
    auto& guard = *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_00988F1C));
    if ((*reinterpret_cast<const volatile unsigned char*>(&guard) & 1u) == 0u) {
        // 6ed224 raises the complete guard word before initialization. Native
        // state0 cleanup is the empty 627300 destructor; the guard stays raised.
        guard = guard | 1u;
        Initialize(stream);
        ::nfs::runtime::ExitRegistry::RegisterAtExit([] {});
    }
    return *stream;
#endif
}

void SimulationRandom::Reset() {
    auto& words = *static_cast<volatile SimulationRandom*>(this);
    const unsigned factor = words.multiplier;
    const unsigned rounds = factor % 50u;
    words.state = 0xf874af01u;
    words.product = 0u;
    words.draws = 0u;
    if (rounds == 0u) return;
    unsigned value = 0xf874af01u;
    unsigned fullProduct = 0u;
    for (unsigned left = rounds; left != 0u; --left) {
        fullProduct = factor * value;
        value = fullProduct & 0xffffu;
    }
    words.state = value;
    words.product = fullProduct;
    words.draws = rounds;
}

unsigned SimulationRandom::Next() {
    auto& words = *static_cast<volatile SimulationRandom*>(this);
    words.draws = words.draws + 1u;
    const unsigned factor = words.multiplier;
    const unsigned previous = words.state;
    const unsigned fullProduct = factor * previous;
    words.product = fullProduct;
    words.state = fullProduct & 0xffffu;
    return (words.product >> 8) & 0xffffu;
}

math::Calculation SimulationRandom::UnitResult(unsigned& drawn) {
    const unsigned next = Next();
    *static_cast<volatile unsigned*>(&drawn) = next;
    const int value = std::bit_cast<int>(next);
#if defined(__x86_64__)
    return value * 0x1p-16;
#else
    return static_cast<long double>(value) * NFS_OBJ(sharedFixed16Unit);
#endif
}
math::Calculation SimulationRandom::Unit() {
    unsigned drawn;
    return UnitResult(drawn);
}
math::Calculation SimulationRandom::FloatRangeArgument(const float& range, unsigned* drawn) {
    const unsigned next = Next();
    if (drawn != nullptr) *static_cast<volatile unsigned*>(drawn) = next;
    const int value = std::bit_cast<int>(next);
    // The generator may alias the physical range cell. Load it after Next.
    const float scale = *static_cast<const volatile float*>(&range);
#if defined(__x86_64__)
    return math::WithPrecision([&]<class Real>() -> double {
        if constexpr (sizeof(Real) == sizeof(float)) {
            // Keep the product in the normal binary32 range for PC24 rounding.
            // Undo the exact power-of-two scaling in the wide return type.
            const unsigned exponent = (std::bit_cast<unsigned>(scale) >> 23) & 255u;
            if (exponent < 64u) {
                const float product = value * (scale * 0x1p80f);
                return static_cast<double>(product) * 0x1p-96;
            }
            if (exponent >= 224u && exponent < 255u) {
                const float product = value * (scale * 0x1p-64f);
                return static_cast<double>(product) * 0x1p48;
            }
        }
        return static_cast<Real>(value) * scale * Real{0x1p-16};
    });
#else
    return static_cast<long double>(value) * scale * NFS_OBJ(sharedFixed16Unit);
#endif
}
math::Calculation SimulationRandom::FloatRange(float range) {
    return FloatRangeArgument(range);
}
int SimulationRandom::IntegerRangeArgument(const int& range) {
    const unsigned value = Next();
    const int scale = *static_cast<const volatile int*>(&range);
    const unsigned fullProduct = value * std::bit_cast<unsigned>(scale);
    return std::bit_cast<int>(fullProduct) >> 16;
}
int SimulationRandom::IntegerRange(int range) {
    return IntegerRangeArgument(range);
}
}  // namespace nfs::sim
