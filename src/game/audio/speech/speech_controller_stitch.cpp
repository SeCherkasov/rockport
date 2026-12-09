#include "game/audio/speech/speech_controller.h"

#include "core/hook.h"
#include "game/audio/voices/stitch_playback.h"
#include "game/audio/voices/stitch_wrapper.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
unsigned RandomBelow(unsigned bound);
long double RandomScaled(float scale);
}
namespace nfs::audio {
void ReleaseGlobal_4b0cd0(void* block);
namespace {
template<class T> volatile T& Field(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
struct StitchCreation {
    SpeechController* self;
    volatile unsigned* argument;
    void* descriptor;
    unsigned reply = 0;
    volatile int stage = -1;
};
void ReleaseCreation(void* payload) {
    auto& creation = *static_cast<StitchCreation*>(payload);
    const int stage = creation.stage;
    creation.stage = -1;
    if (stage == 0) {
        // 87F8E0 reads the actual reused incoming S4 cleanup cell.
        ReleaseGlobal_4b0cd0(reinterpret_cast<void*>(*creation.argument));
    }
}
// 6FF9B2 publishes the settings packet before removing the allocation credit.
__attribute__((naked, noipa))
unsigned PlayCreated(void*, const void*, volatile int*) {
    asm volatile("movl 4(%%esp),%%eax\n\tmovl 8(%%esp),%%edx\n\t"
                 "movl 12(%%esp),%%ecx\n\tpushl %%edx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tmovl $-1,(%%ecx)\n\t"
                 "movl %%eax,%%ecx\n\tcall %c[play]\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret"
        : : [play] "i"(&cStichWrapper_Play) : "memory");
}
void CreateStitch(void* payload) {
    auto& creation = *static_cast<StitchCreation*>(payload);
    void* const allocation = CodeAt<void*(unsigned)>(0x004b0cc0u)(0x6cu);
    // The allocator's return, including null, replaces native urgent S4.
    *creation.argument = reinterpret_cast<unsigned>(allocation);
    creation.stage = 0;
    void* const wrapper = allocation != nullptr
        ? cStichWrapper_cStichWrapper(allocation, creation.descriptor) : nullptr;
    static_cast<volatile SpeechController*>(creation.self)->owned98 = wrapper;
    creation.reply = PlayCreated(wrapper, creation.self->stitchSettings, &creation.stage);
}
}  // namespace

unsigned SpeechController::PlayStitch(unsigned urgent) {
    return PlayStitchIncoming(this, &urgent);
}
unsigned SpeechController::PlayStitchIncoming(SpeechController* self, volatile unsigned* argument) {
    auto& storage = *static_cast<volatile SpeechController*>(self);
    const unsigned playback44 = storage.playback44;
    if (playback44 == 0) return playback44;
    void* const owned = storage.owned98;
    if (owned != nullptr) return reinterpret_cast<unsigned>(owned);
    const unsigned flags = storage.flags28 >> 10;
    if ((flags & 1u) == 0) return flags;
    // Native reads only the low byte, after all three guards.
    const bool urgent = *reinterpret_cast<const volatile unsigned char*>(argument) != 0;
    unsigned which;
    if (urgent) {
        // Keep the random draw wide through the memory-float comparison;
        // unordered follows the same 7..21 branch as less/equal.
        const long double draw = math::RandomScaled(1.0f);
        if (draw > Global<float>(NFS_AT(rdata_008B1D84))) {
            which = math::RandomBelow(4);
        } else {
            which = math::RandomBelow(15) + 7u;
        }
    } else {
        which = math::RandomBelow(6) + 4u;
    }
    void* const world = Global<void*>(NFS_AT(bss_00911FA8));
    void* const playback = Field<void*>(world, 0x88);
    void* const descriptor = reinterpret_cast<void*>(GetStitch_4ba760(playback, 2u, which));
    StitchCreation creation{self, argument, descriptor};
    platform::RunWithRuntimeCleanup(CreateStitch, ReleaseCreation, &creation);
    return creation.reply;
}
unsigned NFS_THISCALL SpeechController::PlayStitchEntry(SpeechController*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 8\n\tcall %c[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&SpeechController::PlayStitchIncoming) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x006ff8e0, nfs::audio::SpeechController::PlayStitchEntry);
NFS_DIAGNOSTIC_CODE(0x006ff8e0, nfs::audio::SpeechController::PlayStitchEntry);
