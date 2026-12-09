#if defined(__x86_64__)
#include "game/audio/vehicle/precollision_sound.h"
namespace nfs::audio {
void PreCollisionSound::UpdateState(unsigned stepWord) {UpdatePreCollisionState(*this,stepWord);}
void PreCollisionSound::UpdateParameters() {PublishPreCollisionParameters(*this);}
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/voices/stitch_playback.h"
#include "game/audio/vehicle/precollision_sound.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void* NFS_THISCALL cStichWrapper_cStichWrapper(void*, void*);
void BeginPreCollisionFade(PreCollisionSound*);
}
namespace nfs::sweep24 {
void DescribeCode_4dd540(int, int*, int*, int*);
}
namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
float Constant(unsigned address) { return *reinterpret_cast<volatile float*>(address); }
void DeleteWrapper(void* wrapper) {
    using Delete = void NFS_THISCALL(void*, unsigned);
    auto* const table = *static_cast<Delete***>(wrapper);
    table[0](wrapper, 1);
}
// FST updates the timer, but its comparison still consumes the wide difference.
__attribute__((naked, noinline)) void SubtractCooldown(PreCollisionSound*, volatile unsigned*) {
    asm volatile(
        "movl 4(%%esp), %%ecx\n\tmovl 8(%%esp), %%edx\n\t"
        "flds 0x30(%%ecx)\n\tfsubs (%%edx)\n\tfsts 0x30(%%ecx)\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tfnstsw %%ax\n\ttestb $5, %%ah\n\tjp 1f\n\t"
        "movl $0, 0x30(%%ecx)\n\t1: ret" : : : "memory");
}
// Native speed/curve/clamp window. The actual incoming step word is reused as
// each float rounding destination; FST comparisons retain the wide x87 value.
__attribute__((naked, noinline)) void SampleSpeedLevel(void*, volatile unsigned*) {
    asm volatile(
        "pushl %%edi\n\tmovl 8(%%esp), %%eax\n\tmovl 12(%%esp), %%edi\n\t"
        "flds 0x58(%%eax)\n\tpushl %%ecx\n\tflds 0x54(%%eax)\n\t"
        "movl $" NFS_ASM_AT(nfs_audio_tunnel_speed_curve, +0x0, 0x00914900) ", %%ecx\n\tflds 0x50(%%eax)\n\t"
        "fld %%st(0)\n\tfmul %%st(1), %%st\n\tfld %%st(2)\n\tfmul %%st(3), %%st\n\t"
        "faddp %%st, %%st(1)\n\tfld %%st(3)\n\tfmul %%st(4), %%st\n\tfaddp %%st, %%st(1)\n\t"
        "fstp %%st(3)\n\tfstp %%st(0)\n\tfstp %%st(0)\n\tfsqrt\n\tfstps (%%esp)\n\t"
        "call " NFS_ASM_CODE(4957584) "\n\tfsts (%%edi)\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tfnstsw %%ax\n\ttestb $0x41, %%ah\n\tjne 2f\n\t"
        "flds (%%edi)\n\tflds " NFS_ASM_AT(sharedFloat0p99, +0x0, 0x00895c40) "\n\tfcomps (%%edi)\n\t"
        "fnstsw %%ax\n\ttestb $5, %%ah\n\tjp 1f\n\tfstp %%st(0)\n\t"
        "flds " NFS_ASM_AT(sharedFloat0p99, +0x0, 0x00895c40) "\n\t1: fmuls " NFS_ASM_AT(sharedSignedByteMaximum, +0x0, 0x00896ab4) "\n\t"
        "fsts (%%edi)\n\tfcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tfnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\tjne 3f\n\tflds (%%edi)\n\tflds " NFS_ASM_AT(sharedSignedByteMaximum, +0x0, 0x00896ab4) "\n\t"
        "fcomps (%%edi)\n\tfnstsw %%ax\n\ttestb $5, %%ah\n\tjp 4f\n\t"
        "fstp %%st(0)\n\tmovl $0x42fe0000, (%%edi)\n\tjmp 5f\n\t"
        "2: flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tjmp 1b\n\t"
        "3: flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t4: fstps (%%edi)\n\t"
        "5: popl %%edi\n\tret" : : : "memory");
}
// The allocation argument precedes all six settings writes, in native order.
__attribute__((naked, noinline)) void* AllocateWrapper(unsigned*) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\tpushl $0x6c\n\tmovl $0, (%%eax)\n\t"
        "movl $0, 0x10(%%eax)\n\tmovl $0, 0x14(%%eax)\n\tmovl $0, 0xc(%%eax)\n\t"
        "movl $0, 8(%%eax)\n\tmovl $0, 4(%%eax)\n\t"
        "call " NFS_ASM_CODE(4918464) "\n\taddl $4, %%esp\n\tret" : : : "memory");
}
// Settings pointer is already outgoing while the raw-allocation credit ends
// and the wrapper is published. Native calls Play on the null path as well.
__attribute__((naked, noinline)) void PublishAndPlay(PreCollisionSound*, void*, unsigned*, volatile int*) {
    asm volatile(
        "pushl %%ebx\n\tmovl 8(%%esp), %%ecx\n\tmovl 12(%%esp), %%eax\n\t"
        "movl 16(%%esp), %%edx\n\tmovl 20(%%esp), %%ebx\n\tpushl %%edx\n\t"
        "movl $-1, (%%ebx)\n\tmovl %%eax, 0x50(%%ecx)\n\tmovl %%eax, %%ecx\n\t"
        "call " NFS_ASM_CODE(5043488) "\n\tpopl %%ebx\n\tret" : : : "memory");
}
struct WrapperCreation {
    PreCollisionSound* sound;
    void* stitch;
    volatile unsigned* allocationCell;
    volatile int stage = -1;
    unsigned settings[6];
};
void ReleaseCreation(void* payload) {
    auto& context = *static_cast<WrapperCreation*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    if (stage == 0)
        CodeAt<void(void*)>(0x004b0cd0u)(reinterpret_cast<void*>(*context.allocationCell));
}
void PlayStitch(PreCollisionSound* sound, void* stitch, volatile unsigned& allocationCell) {
    WrapperCreation context;
    context.sound = sound;
    context.stitch = stitch;
    context.allocationCell = &allocationCell;
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<WrapperCreation*>(payload);
        void* const raw = AllocateWrapper(context.settings);
        // Native reuses the actual incoming step word as the allocation credit.
        *context.allocationCell = reinterpret_cast<unsigned>(raw);
        context.stage = 0;
        void* wrapper = raw;
        if (wrapper != nullptr)
            wrapper = cStichWrapper_cStichWrapper(wrapper, context.stitch);
        PublishAndPlay(context.sound, wrapper, context.settings, &context.stage);
    }, ReleaseCreation, &context);
}
}
void PreCollisionSound::UpdateState(volatile unsigned& stepCell) {
    auto* const fields = static_cast<volatile PreCollisionSound*>(this);
    const unsigned firstStep = stepCell;
    fade.Advance(firstStep);
    SubtractCooldown(this, &stepCell);
    Field<unsigned>(fields->levels, 8) = 0;
    if (fields->running != 0) {
        Field<unsigned>(fields->levels, 8) = 0x7fff;
        asm volatile("flds %1\n\tfadds %0\n\tfstps %0"
            : "+m"(fields->elapsed) : "m"(stepCell) : "st", "memory");
        if (fields->wrapper == nullptr) {
            void* const motion = Field<void*>(fields->car, 0x34);
            SampleSpeedLevel(motion, &stepCell);
            int first;
            int count;
            int modulus;
            sweep24::DescribeCode_4dd540(0xb, &first, &count, &modulus);
            const int remainder = *reinterpret_cast<volatile int*>(NFS_AT(bss_00914ABC)) % modulus;
            const float level = __builtin_bit_cast(float, static_cast<unsigned>(stepCell));
            const int whole = math::IntegerConversion::ToInt32(
                static_cast<long double>(count) * level * Constant(NFS_AT(rdata_008987A4)));
            void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
            const unsigned which = static_cast<unsigned>(remainder) -
                static_cast<unsigned>(whole) * static_cast<unsigned>(modulus) + static_cast<unsigned>(first);
            void* const playback = Field<void*>(world, 0x88);
            *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_00914ABC)) = static_cast<unsigned>(remainder) + 1;
            void* const stitch = reinterpret_cast<void*>(Named<unsigned NFS_THISCALL(void*, unsigned, unsigned)>(&GetStitch_4ba760)(
                playback, 1u, which));
            PlayStitch(this, stitch, stepCell);
        }
        if (fields->touched == 0 || fields->elapsed > Constant(NFS_AT(rdata_00897D9C)))
            BeginPreCollisionFade(this);
    }
    if (fields->fading != 0 && fields->fade.value < Constant(NFS_AT(earlySharedFloat0p01))) {
        void* const wrapper = fields->wrapper;
        if (wrapper != nullptr) DeleteWrapper(wrapper);
        fields->wrapper = nullptr;
        fields->fading = 0;
    }
}
void PreCollisionSound::UpdateParameters() {
    auto* const fields = static_cast<volatile PreCollisionSound*>(this);
    void* const wrapper = fields->wrapper;
    if (wrapper != nullptr) {
        if (Field<unsigned char>(wrapper, 0x20) == 0) {
            DeleteWrapper(wrapper);
            fields->wrapper = nullptr;
        } else {
            void* const packed = fields->packedParameters;
            volatile unsigned packet[6];
            packet[1] = 0x7fff;
            packet[0] = 0;
            packet[3] = 0;
            packet[4] = 0;
            packet[5] = 0;
            packet[2] = 0x1000;
            const int level = packed != nullptr ? (Field<int>(packed) >> 16) & 0x7fff : 0;
            packet[1] = static_cast<unsigned>(math::IntegerConversion::ToInt32(
                static_cast<long double>(level) * fields->fade.value));
            unsigned pitch = 0;
            if (packed != nullptr) {
                void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
                void* const gate = Field<void*>(world, 0x24);
                const unsigned open = Field<unsigned>(gate, 0x24);
                const unsigned word = Field<unsigned>(packed);
                if (open != 0) pitch = word & 0xffff;
            }
            packet[3] = pitch;
            CodeAt<void NFS_THISCALL(void*, volatile unsigned*)>(0x004cd570u)(wrapper, packet);
        }
    }
    fields->touched = 0;
}
}  // namespace nfs::audio
#endif
