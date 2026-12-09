#if defined(__x86_64__)
#include "game/audio/vehicle/carsfx_turbo.h"
namespace nfs::audio {
unsigned TurboSound::IsDone() { return TurboSoundDone(*this); }
void TurboSound::Drive(unsigned step) { DriveTurboSound(*this, step); }
int TurboSound::PlayBlowoff(volatile unsigned& owner) { return PlayTurboBlowoff(*this, owner); }
int TurboSound::StartLoop(const unsigned (&cells)[5]) { return StartTurboLoop(*this, cells); }
void TurboSound::ReleaseVoices() { ReleaseTurboSoundVoices(*this); }
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/audio/state/audio_resource_labels.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/vehicle/carsfx_turbo.h"
#include "game/audio/curves/interpolation_line.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/integer_conversion_x87.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* p, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(p) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
void ReleaseCsis(void* held) {
    void* const listener = Field<void*>(held);
    if (listener != nullptr) CodeAt<void NFS_THISCALL(void*)>(0x00831782u)(listener);
    CodeAt<void(void*)>(0x00831682u)(held);
}
// Pitch/key/zero remain pending while the second x87 conversion runs.
__attribute__((naked, noinline)) void* BuildBlowoff(TurboSound*, void*, volatile unsigned*) {
    asm volatile(
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3, -8\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6, -12\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7, -16\n\t"
        "movl 16(%%esp), %%esi\n\tmovl 20(%%esp), %%edi\n\tmovl 24(%%esp), %%ebx\n\t"
        "movl 0x18(%%esi), %%ecx\n\tflds 0x64(%%ecx)\n\tcall " NFS_ASM_TRUNCATE_X87 "\n\t"
        "flds 0x70(%%esi)\n\tmovl (%%ebx), %%edx\n\tfmuls " NFS_ASM_AT(sharedFloat1024, +0x0, 0x00898760) "\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tcall " NFS_ASM_TRUNCATE_X87 "\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmovl 0x64(%%esi), %%eax\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%edi, %%ecx\n\tcall " NFS_ASM_CODE(5080864) "\n\t.cfi_adjust_cfa_offset -24\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret" : : : "memory");
}
// 4ED281..2C3: first/third/fifth are read after ftol, from actual cells.
__attribute__((naked, noinline)) void* BuildLoop(TurboSound*, void*, volatile unsigned*, int) {
    asm volatile(
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3, -8\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6, -12\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7, -16\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5, -20\n\t"
        "movl 20(%%esp), %%ebp\n\tmovl 24(%%esp), %%edi\n\tmovl 32(%%esp), %%ebx\n\t"
        "movl 0x18(%%ebp), %%eax\n\tflds 0x64(%%eax)\n\tmovl 0x10(%%ebp), %%eax\n\t"
        "xorl %%esi, %%esi\n\ttestl %%eax, %%eax\n\tjz 2f\n\t"
        "movl " NFS_ASM_AT(bss_00911FA8, +0x0, 0x00911fa8) ", %%ecx\n\tmovl 0x24(%%ecx), %%edx\n\t"
        "movl (%%eax), %%esi\n\tmovl 0x24(%%edx), %%eax\n\ttestl %%eax, %%eax\n\t"
        "jnz 1f\n\txorl %%esi, %%esi\n\tjmp 2f\n\t1: andl $0xffff, %%esi\n\t"
        "2: call " NFS_ASM_TRUNCATE_X87 "\n\t"
        "movl 28(%%esp), %%edx\n\tmovl 8(%%edx), %%ecx\n\tmovl (%%edx), %%ebp\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmovl 16(%%edx), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\tmovl %%edi, %%ecx\n\t"
        "call " NFS_ASM_CODE(5080864) "\n\t.cfi_adjust_cfa_offset -24\n\t"
        "popl %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret" : : : "memory");
}
// Last two words precede the fresh source stamp load/store.
__attribute__((naked, noinline)) void ResetFade(TurboSound*, unsigned) {
    asm volatile("movl 4(%%esp), %%ecx\n\tmovl 8(%%esp), %%eax\n\tmovl 0x18(%%ecx), %%edx\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tpushl $1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movw %%ax, 0x1c(%%ecx)\n\tmovl 0x3c(%%edx), %%eax\n\tpushl $0x3f800000\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0x3f800000\n\t.cfi_adjust_cfa_offset 4\n\tmovl %%eax, 0x68(%%ecx)\n\t"
        "addl $0x3c, %%ecx\n\tcall " NFS_ASM_CODE(4915888) "\n\t.cfi_adjust_cfa_offset -16\n\tret"
        : : : "memory");
}
struct VoiceCreation {
    TurboSound* sound;
    volatile unsigned* cells;
    void* volatile raw = nullptr;
    void* heldVoice = nullptr;
    volatile int stage = -1;
    int level = 0;
    bool loop = false;
};
void ReleaseCreation(void* payload) {
    auto& context = *static_cast<VoiceCreation*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    if (stage == 0) {
        void* const raw = context.loop ? reinterpret_cast<void*>(context.cells[1]) : context.raw;
        CodeAt<void(void*)>(0x004d8710u)(raw);
    }
}
}
void TurboSound::ReleaseVoices() {
    auto* const fields = static_cast<volatile TurboSound*>(this);
    void* const first = fields->blowoffVoice;
    if (first != nullptr) {
        ReleaseCsis(first);
        fields->blowoffVoice = nullptr;
        Global<unsigned>(NFS_AT(bss_009142F0)) -= 1u;
    }
    void* const second = fields->loopVoice;
    if (second != nullptr) {
        ReleaseCsis(second);
        fields->loopVoice = nullptr;
        Global<unsigned>(NFS_AT(bss_009142F4)) -= 1u;
    }
}
unsigned TurboSound::IsDone() {
    void* const voice = static_cast<volatile TurboSound*>(this)->blowoffVoice;
    if (voice == nullptr) return 1;
    void* const listener = Field<void*>(voice);
    unsigned state = 0;
    if (listener != nullptr) {
        MessageBankNodeLists::ReadReferenceCount(listener, &state);
        if (state == 1) return 1;
    }
    return static_cast<volatile TurboSound*>(this)->fadeValue == Global<float>(NFS_AT(sharedFloatZero)) ? 1 : 0;
}
void TurboSound::Drive(unsigned stepBits) {
    auto* const fields = static_cast<volatile TurboSound*>(this);
    if (fields->blowoffVoice == nullptr) return;
    reinterpret_cast<InterpolationLine*>(fade)->Advance(stepBits);
    if (Field<float>(fields->source, 0x70) > Global<float>(NFS_AT(data_008EFA64)) &&
        Field<unsigned>(this, 0x50) == 0x3f800000u) {
        const int state = Field<int>(fields->blowoffRecord, 0x38);
        if (state != 3 && state == 0)
            reinterpret_cast<InterpolationLine*>(fade)->Initialize(
                0x3f800000u, 0, 0x96, 0);
    }
    if (static_cast<unsigned char>(IsDone()) == 0) return;
    void* const voice = fields->blowoffVoice;
    if (voice != nullptr) {
        ReleaseCsis(voice);
        fields->blowoffVoice = nullptr;
        Global<unsigned>(NFS_AT(bss_009142F0)) -= 1u;
    }
}
int TurboSound::PlayBlowoff(volatile unsigned& ownerCell) {
    auto* const fields = static_cast<volatile TurboSound*>(this);
    if (fields->enabled == 0 || Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) != 1 || fields->blowoffVoice != nullptr) return 0;
    const float fraction = fields->fraction;
    fields->variant = 1;
    if (fraction > Global<float>(NFS_AT(sharedFloatThreeQuarters)))
        fields->variant = static_cast<unsigned>(CodeAt<int NFS_THISCALL(void*, int)>(0x004aecf0u)(
            Global<void*>(NFS_AT(bss_00911FA8)), 2)) + 2u;
    long double count;
    if (fields->variant == 1) {
        void* const record = Field<void*>(fields->attributes, 8);
        const int sign = Field<int>(record, 0x18);
        count = Field<int>(record, 0x18);
        if (sign < 0) count += Global<float>(NFS_AT(sharedUnsigned32WrapFloat));
    } else {
        void* const record = Field<void*>(fields->attributes, 8);
        const int raw = Field<int>(record, 0x1c);
        count = raw;
        if (raw < 0) count += Global<float>(NFS_AT(sharedUnsigned32WrapFloat));
    }
    fields->blowoffLevel = math::IntegerConversion::ToInt32(count * fields->fraction);
    CodeAt<void NFS_THISCALL(void*, const char*)>(0x004ae980u)(
        Global<void*>(NFS_AT(bss_00911FA8)), TurboSoundLabel());
    VoiceCreation context{this, &ownerCell};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<VoiceCreation*>(payload);
        void* const raw = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x1c);
        context.raw = raw;
        context.stage = 0;
        void* const made = raw != nullptr ? BuildBlowoff(context.sound, raw, context.cells) : nullptr;
        auto* const fields = static_cast<volatile TurboSound*>(context.sound);
        fields->blowoffVoice = made;
        Global<unsigned>(NFS_AT(bss_009142F0)) += 1u;
        context.heldVoice = fields->blowoffVoice;
        context.stage = -1;
    }, ReleaseCreation, &context);
    void* const voice = context.heldVoice;
    unsigned held = 0;
    if (voice != nullptr) {
        void* const listener = Field<void*>(voice);
        ownerCell = 0;
        if (listener != nullptr) MessageBankNodeLists::ReadReferenceCount(listener, &ownerCell);
        held = ownerCell;
    }
    ResetFade(this, held);
    return 0;
}
int TurboSound::StartLoop(volatile unsigned* cells) {
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) != 1) return 0;
    void* const packed = static_cast<volatile TurboSound*>(this)->packedParameters;
    const unsigned high = packed != nullptr ? (Field<unsigned>(packed) >> 16) & 0x7fff : 0;
    const int level = static_cast<int>(high * cells[1]) >> 15;
    CodeAt<void NFS_THISCALL(void*, const char*)>(0x004ae980u)(
        Global<void*>(NFS_AT(bss_00911FA8)), reinterpret_cast<const char*>(NFS_AT(rdata_0089913C, 4)));
    VoiceCreation context{this, cells};
    context.level = level;
    context.loop = true;
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<VoiceCreation*>(payload);
        void* const raw = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x1c);
        context.cells[1] = reinterpret_cast<unsigned>(raw);
        context.stage = 0;
        void* const made = raw != nullptr ? BuildLoop(context.sound, raw, context.cells, context.level) : nullptr;
        static_cast<volatile TurboSound*>(context.sound)->loopVoice = made;
        Global<unsigned>(NFS_AT(bss_009142F4)) += 1u;
        context.stage = -1;
    }, ReleaseCreation, &context);
    return 0;
}
}  // namespace nfs::audio

#endif
