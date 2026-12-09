#if defined(__x86_64__)
#include "game/anim/channels/door_fade_channels.h"
#include "game/anim/channels/channel_numeric.h"
namespace nfs::anim {
constinit DoorFadeState doorFadeState{};
constinit DoorFadeValues doorFadeOutput{};
void DoorFadeChannels::Advance(unsigned step) { AdvanceArgument(&step); }
void DoorFadeChannels::AdvanceArgument(const volatile unsigned* step) {
    AdvanceDoorFades(DoorFadeChannelsState(),DoorFadeChannelsOutput(),*step);
}
}
#else
#include "game/anim/channels/door_fade_channels.h"
#include "game/anim/channels/door_fade_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
constinit DoorFadeState doorFadeState{};
constinit DoorFadeValues doorFadeOutput{};

namespace {
struct FadeChannel {
    volatile float& elapsed;
    volatile float& duration;
    const volatile float& start;
    const volatile float& delta;
    volatile float& output;

    static FadeChannel Borrow(unsigned index) {
        volatile auto& state = DoorFadeChannelsState();
        volatile auto& output = DoorFadeChannelsOutput();
        return {state.elapsed[index], state.duration[index], state.start[index],
                state.delta[index], output[index]};
    }
    bool IsActive() const {
        unsigned char active;
        asm volatile("flds %[zero]\n\tflds %[duration]\n\tfucompp\n\t"
                     "fnstsw %%ax\n\ttest $0x44,%%ah\n\tsetp %[active]"
            : [active] "=qm"(active)
            : [zero] "m"(*reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero))),
              [duration] "m"(duration) : "eax", "cc", "memory", "st", "st(1)");
        return active != 0;
    }
    bool AdvancePastLeadIn(const volatile unsigned& step) {
        unsigned char past;
        // FST32 publishes the rounded word but leaves the wide sum in ST0
        // for the first comparison. Reloading elapsed here would change it.
        asm volatile("flds %[elapsed]\n\tfadds %[step]\n\tfsts %[elapsed]\n\t"
                     "fcomps %[zero]\n\tfnstsw %%ax\n\ttest $0x41,%%ah\n\tsetp %[past]"
            : [elapsed] "+m"(elapsed), [past] "=qm"(past)
            : [step] "m"(step),
              [zero] "m"(*reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero)))
            : "eax", "cc", "memory", "st");
        return past != 0;
    }
    bool IsBeforeEnd() const {
        unsigned char before;
        // This comparison deliberately reloads the published 32-bit elapsed.
        asm volatile("flds %[elapsed]\n\tfcomps %[duration]\n\tfnstsw %%ax\n\t"
                     "test $5,%%ah\n\tsetnp %[before]"
            : [before] "=qm"(before)
            : [elapsed] "m"(elapsed), [duration] "m"(duration)
            : "eax", "cc", "memory", "st");
        return before != 0;
    }
    void PublishStart() {
        // The native lead-in is a word copy, including signaling-NaN bits.
        asm volatile("movl %[start],%%eax\n\tmovl %%eax,%[output]"
            : [output] "=m"(output) : [start] "m"(start) : "eax", "memory");
    }
    void PublishRamp() {
        asm volatile("flds %[elapsed]\n\tfdivs %[duration]\n\tfmuls %[delta]\n\t"
                     "fadds %[start]\n\tfstps %[output]"
            : [output] "=m"(output)
            : [elapsed] "m"(elapsed), [duration] "m"(duration),
              [delta] "m"(delta), [start] "m"(start) : "memory", "st");
    }
    void Finish() {
        // Hold delta in wide ST0 before retiring duration, then read start.
        asm volatile("flds %[delta]\n\tmovl $0,%[duration]\n\t"
                     "fadds %[start]\n\tfstps %[output]"
            : [duration] "=m"(duration), [output] "=m"(output)
            : [delta] "m"(delta), [start] "m"(start) : "memory", "st");
    }
    void Advance(const volatile unsigned& step) {
        if (!IsActive()) return;
        if (!AdvancePastLeadIn(step)) PublishStart();
        else if (IsBeforeEnd()) PublishRamp();
        else Finish();
    }
};
} // namespace

void DoorFadeChannels::AdvanceArgument(const volatile unsigned* step) {
    // Fixed native order; no state from one channel is cached for the next.
    for (unsigned index = 0; index != kDoorFadeChannelCount; ++index)
        FadeChannel::Borrow(index).Advance(*step);
}
} // namespace nfs::anim

extern "C" __attribute__((noipa, force_align_arg_pointer))
void DoorFadeChannelsAdvanceBody(const volatile unsigned* step) {
    nfs::anim::DoorFadeChannels::AdvanceArgument(step);
}
namespace nfs::anim {
__attribute__((naked)) void DoorFadeChannels::Advance(unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [body] "i"(&DoorFadeChannelsAdvanceBody) : "memory");
}
} // namespace nfs::anim
NFS_BIND_CODE(0x00447400, nfs::anim::DoorFadeChannels::Advance);
NFS_DIAGNOSTIC_CODE(0x00447400, nfs::anim::DoorFadeChannels::Advance);

#endif
