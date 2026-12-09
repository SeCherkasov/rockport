#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/voices/stitch_loop_detail.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/memory/pools/slotpool.h"

namespace nfs::audio {
using namespace loopdetail;
// Publication of the selected voice precedes the settings PUSH; the settings
// overlap the voice itself and must remain pending through the three stores.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void StitchLoop::StartVoice(unsigned slot, StitchWrapper* voice) {
    StitchLoop* const self = this;
    asm volatile("mov %[self],%%eax\n\tmov %[slot],%%edx\n\t"
        "mov %%esi,8(%%eax,%%edx,4)\n\tlea 4(%%esi),%%eax\n\tpush %%eax\n\t"
        "mov %%esi,%%ecx\n\tmovl $0,16(%%esi)\n\tmovl $0,8(%%esi)\n\t"
        "movl $0,12(%%esi)\n\tcall %P[play]"
        : "+S"(voice) : [self] "m"(self), [slot] "m"(slot),
          [play] "i"(&cStichWrapper_Play)
        : "eax", "ecx", "edx", "memory", "cc",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void StitchLoop::RetireVoices(const void* settings) {
    for (unsigned index = 0; index != 2; ++index) {
        StitchWrapper* voice = voices[index];
        if (voice == nullptr) continue;
        cStichWrapper_Update(voice, settings);
        voice = voices[index];
        // Preserve the native BYTE read before its subsequent null test.
        const unsigned char pending = Byte(voice, 0x20);
        if (pending != 0) continue;
        if (Opaque(voice) != nullptr) DeleteVoice(voice);
        voices[index] = nullptr;
    }
}
void StitchLoop::RefillVoice(unsigned slot) {
    void* block = static_cast<memory::SlotPool*>(NFS_OBJ(bss_009120C8, .field_00))->AllocateChain(1, nullptr);
    auto* voice = static_cast<StitchWrapper*>(block);
    if (voice != nullptr) {
        // This particular native inline construction captures the descriptor
        // before the vptr/level stores (the separate constructor reads it late).
        StitchDescriptor* held = descriptor;
        asm volatile("" : "+r"(held) : : "memory");
        voice->vtable = stitchdetail::OwnTable();
        voice->settings.level = 0x7fff;
        voice->settings.unk_08 = 0x1000;
        voice->settings.unk_00 = 0;
        voice->settings.unk_0c = 0;
        voice->settings.unk_10 = 0;
        voice->settings.unk_14 = 0;
        voice->descriptor = held;
        for (unsigned i = 0; i != 18; ++i) voice->samples[i] = nullptr;
    }
    StartVoice(slot, static_cast<StitchWrapper*>(Opaque(static_cast<void*>(voice))));
}
namespace {
// FLD32/FMUL32 stays wide into the existing raw _ftol entry. The low AX is
// subsequently added modulo16; no intermediate F32 publication is introduced.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned CountdownStep(const volatile unsigned* deltaWord) {
    const void* scale = reinterpret_cast<void*>(NFS_AT(earlySharedFloatNegativeThousand));
    unsigned result;
    asm volatile("mov %[delta],%%eax\n\tflds (%%eax)\n\tmov %[scale],%%eax\n\t"
        "fmuls (%%eax)\n\tcall %P[truncate]"
        : "=a"(result) : [delta] "m"(deltaWord), [scale] "m"(scale),
          [truncate] "i"(&::nfs::math::TruncateX87ToInt64)
        : "ecx", "edx", "memory", "cc",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
}
void StitchLoop::Update(const volatile unsigned* arguments) {
    // Native EBP holds the first word once; delta remains in its incoming cell
    // until both wrapper callbacks (which may change that cell) have returned.
    const void* settings = reinterpret_cast<void*>(arguments[0]);
    RetireVoices(settings);
    const unsigned step = CountdownStep(arguments + 1);
    remaining = static_cast<unsigned short>(remaining + step);
    if (__builtin_bit_cast(short, static_cast<unsigned short>(remaining)) >= 0) return;
    remaining = reload;
    int slot = -1;
    if (voices[0] == nullptr) slot = 0;
    if (voices[1] == nullptr) slot = 1;
    else if (slot == -1) return;
    RefillVoice(static_cast<unsigned>(slot));
}
}
