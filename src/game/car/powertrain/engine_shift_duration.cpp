#include "game/car/powertrain/engineracer.h"
#include "game/car/powertrain/enginespline.h"
#include "game/attrib/database/attribute_entries.h"
#include "core/hook.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
// The duration array always starts at +8; flags do not move this native data.
struct __attribute__((may_alias)) TransmissionShiftTiming {
    attrib::Array entries;
    unsigned char unk_08[0x74];
    volatile float scale;

    long double Read(const volatile unsigned& originalIndex,
                     unsigned& physicalReply) const {
        const unsigned count = attrib::ArrayGetCount(&entries);
        const unsigned index = originalIndex;
        physicalReply = count;
        const volatile float* sample;
        if (index < count) {
            const unsigned address = reinterpret_cast<unsigned>(this) +
                                     index * 4u + 8u;
            sample = reinterpret_cast<const volatile float*>(address);
        } else {
            void* const fallback = attrib::DefaultValuePtr(4);
            physicalReply = reinterpret_cast<unsigned>(fallback);
            sample = static_cast<const volatile float*>(fallback);
        }
        // Native loads scale only after the fallback call, then the sample.
        long double factor = scale;
        asm volatile("" : "+t"(factor) : : "memory");
        return factor * *sample;
    }
};
static_assert(offsetof(TransmissionShiftTiming, scale) == 0x7c);
struct NativeShiftDuration {
    long double value;
    unsigned reply;
};
static_assert(offsetof(NativeShiftDuration, reply) == 12);
static_assert(sizeof(NativeShiftDuration) == 16);

__attribute__((noipa, force_align_arg_pointer))
void ReadRacerDuration(EngineRacer* engine, const volatile Word* index,
                       NativeShiftDuration* out) {
    out->value = engine->ShiftDuration(*index, out->reply);
}
__attribute__((noipa, force_align_arg_pointer))
void ReadSplineDuration(EngineSpline* engine, const volatile Word* index,
                        NativeShiftDuration* out) {
    out->value = engine->ShiftDuration(*index, out->reply);
}
} // namespace

long double EngineRacer::ShiftDuration(const volatile unsigned& originalIndex,
                                       unsigned& physicalReply) {
    const auto* const held = reinterpret_cast<const TransmissionShiftTiming*>(
        transmissionRecord);
    return held->Read(originalIndex, physicalReply);
}
long double EngineSpline::ShiftDuration(const volatile unsigned& originalIndex,
                                        unsigned& physicalReply) {
    const auto* const held = reinterpret_cast<const TransmissionShiftTiming*>(
        differentialState);
    return held->Read(originalIndex, physicalReply);
}

// Native packet: ECX receiver, one original index word, RET4, ST0 + EAX.
#define NFS_SHIFT_DURATION_ENTRY(Owner, Helper) \
__attribute__((naked, noipa)) \
long double NFS_THISCALL Owner::ShiftDurationEntry(void*, unsigned) { \
    asm volatile("push %%ebp\n\tmov %%esp,%%ebp\n\tsub $16,%%esp\n\t" \
        "lea -16(%%ebp),%%eax\n\tpush %%eax\n\t" \
        "lea 8(%%ebp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t" \
        "call %c[body]\n\tadd $12,%%esp\n\t" \
        "fldt -16(%%ebp)\n\tmov -4(%%ebp),%%eax\n\tleave\n\tret $4" \
        : : [body] "i"(&Helper) : "memory"); \
}
NFS_SHIFT_DURATION_ENTRY(EngineRacer, ReadRacerDuration)
NFS_SHIFT_DURATION_ENTRY(EngineSpline, ReadSplineDuration)
#undef NFS_SHIFT_DURATION_ENTRY
} // namespace nfs::car

NFS_BIND_CODE(0x00691bd0, nfs::car::EngineRacer::ShiftDurationEntry);
NFS_DIAGNOSTIC_CODE(0x00691bd0, nfs::car::EngineRacer::ShiftDurationEntry);
NFS_BIND_CODE(0x006a0f60, nfs::car::EngineSpline::ShiftDurationEntry);
NFS_DIAGNOSTIC_CODE(0x006a0f60, nfs::car::EngineSpline::ShiftDurationEntry);
