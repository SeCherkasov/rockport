#if defined(__x86_64__)
#include "game/car/powertrain/engine_rpm_display.h"
#include "core/hook.h"
#include <bit>
namespace nfs::car {
namespace {
float Read(const volatile unsigned& word) { return std::bit_cast<float>(unsigned(word)); }
template<class Real> void Store(volatile unsigned& word, Real value) {
    volatile float rounded = static_cast<float>(value);
    word = std::bit_cast<unsigned>(float(rounded));
}
}
math::Calculation EngineRpmDisplay::Smooth(EngineRpmDisplayArguments& input) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const auto flag = static_cast<unsigned char>(input.flagOrLimit);
        const int gear = std::bit_cast<int>(unsigned(input.gear));
        const bool second = (flag != 0 && gear > 2) || gear == 1;
        Real selected = Read(input.target);
        // Original 8AAE0C/10, 8AB24C and 899D6C are 2.5/15/.55/.45.
        Real limit = -Real(second ? 15.0f : 2.5f);
        limit /= Read(input.inertia);
        limit *= Real(1000.0f);
        Store(input.flagOrLimit, limit);
        if (Read(input.step) > 0.0f) {
            Real derivative = Real(Read(input.target)) - Read(input.current);
            derivative /= Read(input.step);
            if (derivative < Read(input.flagOrLimit)) {
                Real candidate = Read(input.flagOrLimit);
                candidate *= Read(input.step);
                candidate += Read(input.current);
                Store(input.flagOrLimit, candidate);
                if (!(candidate < Read(input.target))) selected = Read(input.flagOrLimit);
            }
        }
        selected *= Real(0.55f);
        const Real previous = Real(Read(input.current)) * Real(0.45f);
        return selected + previous;
    });
}
math::Calculation EngineRpmDisplay::SmoothEntry(unsigned flag, int gear, unsigned step,
        unsigned current, unsigned target, unsigned inertia) {
    EngineRpmDisplayArguments input{flag, std::bit_cast<unsigned>(gear), step,
        current, target, inertia};
    return Smooth(input);
}
}
NFS_BIND_CODE(0x006927a0, nfs::car::EngineRpmDisplay::SmoothEntry);
NFS_DIAGNOSTIC_CODE(0x006927a0, nfs::car::EngineRpmDisplay::SmoothEntry);
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/car/powertrain/engine_rpm_display.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::car {
namespace {
float Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
float Read(const volatile unsigned& word) {
    return std::bit_cast<float>(static_cast<unsigned>(word));
}
inline void Ordered(long double& value) {
    asm volatile("" : "+t"(value) : : "memory");
}
inline __attribute__((always_inline))
void Publish(volatile unsigned& word, long double value) {
    asm volatile("fstps %0" : "=m"(word) : "t"(value) : "st", "memory");
}
inline __attribute__((always_inline))
void PublishAndRetain(volatile unsigned& word, long double& value) {
    // Native 692812 stores F32 without popping: the comparison still uses
    // the wide candidate, and only the selected result reloads the F32 word.
    asm volatile("fsts %0" : "=m"(word), "+t"(value) : : "memory");
}
}  // namespace

long double EngineRpmDisplay::Smooth(EngineRpmDisplayArguments& incoming) {
    const unsigned char flag = static_cast<unsigned char>(incoming.flagOrLimit);
    const int gear = std::bit_cast<int>(static_cast<unsigned>(incoming.gear));
    const bool second = (flag != 0 && gear > 2) || gear == 1;

    // Native retains this first target load through both optional guards.
    long double selected = Read(incoming.target);
    Ordered(selected);
    long double limit = Constant(NFS_AT(rdata_008AAE0C) + (second ? 4u : 0u));
    Ordered(limit);
    limit = -limit;
    Ordered(limit);
    limit /= Read(incoming.inertia);
    Ordered(limit);
    limit *= Constant(NFS_AT(sharedMillisecondsPerSecond));
    Publish(incoming.flagOrLimit, limit);

    if (Read(incoming.step) > Constant(NFS_AT(sharedFloatZero))) {
        long double derivative = Read(incoming.target);
        Ordered(derivative);
        derivative -= Read(incoming.current);
        Ordered(derivative);
        derivative /= Read(incoming.step);
        Ordered(derivative);
        if (derivative < Read(incoming.flagOrLimit)) {
            long double candidate = Read(incoming.flagOrLimit);
            Ordered(candidate);
            candidate *= Read(incoming.step);
            Ordered(candidate);
            candidate += Read(incoming.current);
            PublishAndRetain(incoming.flagOrLimit, candidate);
            // Unordered follows the native limit/candidate arm as well.
            if (!(candidate < Read(incoming.target))) {
                selected = Read(incoming.flagOrLimit);
            }
        }
    }

    selected *= Constant(NFS_AT(rdata_008AB24C));
    Ordered(selected);
    long double previous = static_cast<long double>(Read(incoming.current)) *
                           Constant(NFS_AT(rdata_00899D6C));
    Ordered(previous);
    return selected + previous;
}

namespace {
__attribute__((noinline, noipa, force_align_arg_pointer))
long double BorrowRpmDisplay(EngineRpmDisplayArguments* incoming) {
    return EngineRpmDisplay::Smooth(*incoming);
}
}  // namespace

__attribute__((naked, noipa))
long double EngineRpmDisplay::SmoothEntry(
        unsigned, int, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "ret" : : "i"(&BorrowRpmDisplay) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006927a0, nfs::car::EngineRpmDisplay::SmoothEntry);
NFS_DIAGNOSTIC_CODE(0x006927a0, nfs::car::EngineRpmDisplay::SmoothEntry);

#endif
