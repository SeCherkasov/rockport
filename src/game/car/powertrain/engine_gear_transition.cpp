#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/powertrain/enginespline.h"
#include "game/car/powertrain/enginetraffic.h"
#include "game/attrib/database/attribute_entries.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::attrib {
// Existing Traffic duration provider; its body and bindings remain unchanged.
template<unsigned Offset>
long double NFS_THISCALL ScaledSample(void*, unsigned);
}
namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));

// Both samplers carry ST0 and the full EAX reply. Their native packet is
// ECX=engine, one index word, callee RET4. No unsigned prototype is guessed.
__attribute__((noipa, force_align_arg_pointer))
long double ReadDuration(unsigned target, void* receiver, unsigned index,
                         unsigned& physicalReply) {
    long double value;
    unsigned reply = physicalReply;
    asm volatile("push %[index]\n\tcall *%[target]"
        : "=t"(value), "+a"(reply), "+c"(receiver)
        : [index] "r"(index), [target] "r"(target)
        : "edx", "cc", "memory", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    physicalReply = reply;
    return value;
}
inline void Ordered(long double& value) {
    asm volatile("" : "+t"(value) : : "memory");
}
inline __attribute__((always_inline))
void Publish(volatile float& home, long double value) {
    asm volatile("fstps %0" : "=m"(home) : "t"(value) : "st", "memory");
}

// This controls the complete gear-change state transition. The original
// index is sampled only after Count; callbacks can replace its actual home.
template<class Engine>
unsigned ChangeGear(Engine& engine, const attrib::Array* held,
                    const volatile unsigned& originalIndex,
                    unsigned durationProvider) {
    unsigned reply = attrib::ArrayGetCount(held);
    const unsigned index = originalIndex;
    if (index >= reply) return reply & ~0xffu;
    const int previous = engine.selectedGear;
    reply = std::bit_cast<unsigned>(previous);
    const int requested = std::bit_cast<int>(index);
    if (requested == previous || requested < 0) return reply & ~0xffu;

    long double delay = ReadDuration(durationProvider, &engine, index, reply);
    if (requested < previous) {
        delay *= *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatQuarter));
        // The native FMUL precedes the lower-gear index publication; the F32
        // timer publication follows it. Keep both boundaries separately.
        Ordered(delay);
        engine.selectedGear = requested;
        Publish(engine.shiftHold, delay);
    } else {
        Publish(engine.shiftHold, delay);
        engine.selectedGear = requested;
    }
    return (reply & ~0xffu) | 1u;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned SelectSpline(EngineSpline* engine, const volatile Word* index) {
    return engine->SelectGear(*index);
}
__attribute__((noipa, force_align_arg_pointer))
unsigned SelectTraffic(EngineTraffic* engine, const volatile Word* index) {
    return engine->SelectGear(*index);
}
} // namespace

unsigned EngineSpline::SelectGear(const volatile unsigned& originalIndex) {
    const auto* const held = reinterpret_cast<const attrib::Array*>(differentialState);
    return ChangeGear(*this, held, originalIndex,
                      reinterpret_cast<unsigned>(&EngineSpline::ShiftDurationEntry));
}
unsigned EngineTraffic::SelectGear(const volatile unsigned& originalIndex) {
    const auto* const held = reinterpret_cast<const attrib::Array*>(transmissionRecord);
    return ChangeGear(*this, held, originalIndex,
                      reinterpret_cast<unsigned>(&attrib::ScaledSample<0xf0>));
}

// Native receiver is the transmission interface at engine+4C, not enginebase.
#define NFS_GEAR_TRANSITION_ENTRY(Owner, Helper) \
__attribute__((naked, noipa)) \
unsigned NFS_THISCALL Owner::SelectGearEntry(void*, unsigned) { \
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t" \
        ".cfi_adjust_cfa_offset 4\n\tsub $0x4c,%%ecx\n\tpush %%ecx\n\t" \
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\tadd $8,%%esp\n\t" \
        ".cfi_adjust_cfa_offset -8\n\tret $4" \
        : : [body] "i"(&Helper) : "memory"); \
}
NFS_GEAR_TRANSITION_ENTRY(EngineSpline, SelectSpline)
NFS_GEAR_TRANSITION_ENTRY(EngineTraffic, SelectTraffic)
#undef NFS_GEAR_TRANSITION_ENTRY
} // namespace nfs::car

NFS_BIND_CODE(0x006a18f0, nfs::car::EngineSpline::SelectGearEntry);
NFS_DIAGNOSTIC_CODE(0x006a18f0, nfs::car::EngineSpline::SelectGearEntry);
NFS_BIND_CODE(0x006a32e0, nfs::car::EngineTraffic::SelectGearEntry);
NFS_DIAGNOSTIC_CODE(0x006a32e0, nfs::car::EngineTraffic::SelectGearEntry);
