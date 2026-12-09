#if defined(__x86_64__)
#include "game/audio/vehicle/carsfx_rain.h"
namespace nfs::audio {
void RainSound::Update(const volatile float& step) { UpdateRainSound(*this, step); }
void RainSound::Announce() { AnnounceRainSound(*this); }
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/audio/streams/world_streaming_state.h"
#include "game/audio/vehicle/carsfx_rain.h"
#include "game/camera/controllers/camera_moment_messages.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void* Slot_6ff2d0(int);
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
using SoundCall = void NFS_THISCALL(void*);
// 4DD15B..170: field40 is binary32; the comparison consumes the wide result.
__attribute__((naked, noinline)) unsigned FadeExpired(RainSound*, const volatile float*) {
    asm volatile(
        "movl 4(%%esp), %%ecx\n\tmovl 8(%%esp), %%edx\n\t"
        "flds 0x40(%%ecx)\n\tfsubs (%%edx)\n\tfsts 0x40(%%ecx)\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tfnstsw %%ax\n\ttestb $5, %%ah\n\t"
        "setnp %%al\n\tmovzbl %%al, %%eax\n\tret" : : : "memory");
}
// 4DCFBC..4DD046: Hash input, then key/zero/three vectors remain pending.
// The final vector word source C0 is loaded only after C4/C8/CC and reserves.
__attribute__((naked, noinline)) void EmitNotice(RainSound*, void*) {
    asm volatile(
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3, -8\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5, -12\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6, -16\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7, -20\n\t"
        "movl 20(%%esp), %%eax\n\tmovl 24(%%esp), %%ebp\n\tflds 0x28(%%eax)\n\t"
        "pushl $" NFS_ASM_AT(momentStreamEventToken, +0x0, 0x00894b20) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "fcompl " NFS_ASM_AT(sharedDoubleHalf, +0x0, 0x008987a8) "\n\tfnstsw %%ax\n\t"
        "movl $0xd2c5e045, %%ebx\n\ttestb $5, %%ah\n\tjp 1f\n\t"
        "movl $0x016c4fa1, %%ebx\n\t1:\n\tcall " NFS_ASM_CODE(6079040) "\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\tmovl %%eax, %%edi\n\t"
        "movl " NFS_ASM_AT(nfs_math_vector_constants, +0x10, 0x008a2fc4) ", %%ecx\n\t"
        "movl " NFS_ASM_AT(nfs_math_vector_constants, +0x14, 0x008a2fc8) ", %%edx\n\t"
        "movl " NFS_ASM_AT(nfs_math_vector_constants, +0x18, 0x008a2fcc) ", %%esi\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "subl $16, %%esp\n\t.cfi_adjust_cfa_offset 16\n\tmovl %%esp, %%ebx\n\t"
        "movl " NFS_ASM_AT(nfs_math_vector_constants, +0x0c, 0x008a2fc0) ", %%eax\n\t"
        "movl %%eax, (%%ebx)\n\tmovl %%ecx, 4(%%ebx)\n\t"
        "movl %%edx, 8(%%ebx)\n\tmovl %%esi, 12(%%ebx)\n\t"
        "subl $16, %%esp\n\t.cfi_adjust_cfa_offset 16\n\tmovl %%esp, %%ebx\n\t"
        "movl %%eax, (%%ebx)\n\tmovl %%ecx, 4(%%ebx)\n\t"
        "movl %%edx, 8(%%ebx)\n\tmovl %%esi, 12(%%ebx)\n\t"
        "subl $16, %%esp\n\t.cfi_adjust_cfa_offset 16\n\tmovl %%esp, %%ebx\n\t"
        "movl %%eax, (%%ebx)\n\tmovl %%ecx, 4(%%ebx)\n\t"
        "movl %%edx, 8(%%ebx)\n\tmovl %%ebp, %%ecx\n\tmovl %%esi, 12(%%ebx)\n\t"
        "call %P[construct]\n\t.cfi_adjust_cfa_offset -56\n\t"
        "movl %%eax, %%ecx\n\tmovl %%edi, 4(%%eax)\n\tcall " NFS_ASM_CODE(6683376) "\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "popl %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret"
        : : [construct] "i"(&camera::ConstructGamePlayMoment) : "memory");
}
}
void RainSound::Announce() {
    auto* const fields = static_cast<volatile RainSound*>(this);
    if (fields->announced == 1) return;
    void* const module = Slot_6ff2d0(0);
    if (CodeAt<unsigned char NFS_THISCALL(void*)>(0x006ff7a0u)(module) != 1) return;
    unsigned message[18];
    EmitNotice(this, message);
    fields->announced = 1;
}
void RainSound::Update(const volatile float& stepCell) {
    auto* const fields = static_cast<volatile RainSound*>(this);
    fields->previousIntensity = Field<unsigned>(this, 0x28);
    void* const weather = Global<void*>(NFS_AT(bss_00919650, 0x68));
    const float level = weather != nullptr ? Field<float>(weather, 0x28c)
                                           : Global<float>(NFS_AT(sharedFloatZero));
    fields->intensity = level;
    if (level > Global<float>(NFS_AT(earlySharedFloat0p01))) {
        if (fields->voice == nullptr) Play();
    } else if (fields->voice != nullptr && fields->stopping == 0) Stop();
    // Both reads borrow the physical incoming word, on opposite callback sides.
    const float step = stepCell;
    const float clock = fields->thunderClock;
    fields->thunderClock = static_cast<float>(static_cast<long double>(step) + clock);
    if (fields->intensity > Global<float>(NFS_AT(sharedFloatQuarter)) &&
        WorldStreamingState::IsActiveFor(nullptr) == 0 && fields->thunderClock > fields->nextThunder) {
        const unsigned count = fields->thunderCount;
        if (count == 0) {
            Field<unsigned>(this, 0x30) = 0;
            if (fields->announced == 1) fields->announced = 0;
            auto* const table = Field<SoundCall**>(this);
            table[13](this);
            void* const world = Global<void*>(NFS_AT(bss_00911FA8));
            const unsigned roll = static_cast<unsigned>(
                CodeAt<int NFS_THISCALL(void*, int)>(0x004aecf0u)(world, 20));
            const long double drawn = static_cast<long double>(roll);
            const unsigned currentCount = fields->thunderCount;
            const long double interval = drawn + Global<float>(NFS_AT(earlySharedFloatTwentyFive));
            fields->thunderCount = currentCount + 1u;
            fields->nextThunder = static_cast<float>(interval);
        } else {
            const unsigned advanced = count + 1u;
            fields->thunderCount = advanced;
            if (static_cast<int>(advanced) > 32) fields->thunderCount = 0;
        }
    }
    if (fields->stopping != 0 && FadeExpired(this, &stepCell) != 0) {
        auto* const table = Field<SoundCall**>(this);
        table[8](this);
    }
}
}  // namespace nfs::audio

#endif
