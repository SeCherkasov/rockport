#if defined(__x86_64__)
#include "game/car/powertrain/clutch.h"
#include "core/hook.h"
namespace nfs::car {
unsigned Clutch::Engage(const volatile ClutchTimeWord& input, unsigned reply) {
    if (mode != 2u) return reply;
    const bool positive = input.value > 0.0f;
    const unsigned word = input.bits;
    mode = positive ? 1u : 0u;
    remainingTime.bits = word;
    duration.bits = word;
    return word;
}
unsigned Clutch::EngageEntry(void* self, float duration) {
    ClutchTimeWord incoming;
    incoming.value = duration;
    return static_cast<Clutch*>(self)->Engage(incoming, 0u);
}
}
NFS_BIND_CODE(0x006919c0, nfs::car::Clutch::EngageEntry);
NFS_DIAGNOSTIC_CODE(0x006919c0, nfs::car::Clutch::EngageEntry);
#else
#include "game/car/powertrain/clutch.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
__attribute__((noipa, force_align_arg_pointer))
bool PositiveDuration(const volatile float& actualDuration) {
    const auto& zero = *reinterpret_cast<const volatile float*>(
        NFS_AT(sharedFloatZero));
    unsigned short status;
    asm volatile("flds %[duration]\n\tfcomps %[zero]\n\tfnstsw %%ax"
        : "=a"(status)
        : [duration] "m"(actualDuration), [zero] "m"(zero)
        : "memory", "st");
    return (status & 0x4100u) == 0;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned EngageIncoming(Clutch* clutch,
                        const volatile ClutchTimeWord* originalDuration,
                        unsigned incomingReply) {
    return clutch->Engage(*originalDuration, incomingReply);
}
}  // namespace

__attribute__((noipa, force_align_arg_pointer))
unsigned Clutch::Engage(const volatile ClutchTimeWord& originalDuration,
                       unsigned incomingReply) {
    // An inactive clutch leaves both the argument home and physical EAX alone.
    if (mode != 2u) return incomingReply;
    const bool positive = PositiveDuration(originalDuration.value);
    // The native raw MOV follows the comparison. Do not publish a converted
    // float: NaN payloads and signed zero are copied to both timers unchanged.
    const unsigned word = originalDuration.bits;
    mode = positive ? 1u : 0u;
    remainingTime.bits = word;
    duration.bits = word;
    return word;
}

__attribute__((naked, noipa))
unsigned NFS_THISCALL Clutch::EngageEntry(void*, float) {
    asm volatile("lea 4(%%esp), %%edx\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
                 "ret $4" : : "i"(&EngageIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006919c0, nfs::car::Clutch::EngageEntry);
NFS_DIAGNOSTIC_CODE(0x006919c0, nfs::car::Clutch::EngageEntry);

#endif
