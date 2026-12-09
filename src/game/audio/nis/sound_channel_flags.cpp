#include "game/audio/nis/sound_channel_flags.h"
#include "game/audio/state/audio_feature_gates.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/streams/sound_stream_buffer.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// ApplyChannelFlag, zEAXSound.obj.

namespace nfs::audio {

constinit SoundChannelMaskState SoundChannelFlags::masks_{};

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// A read of a fixed address of the game, kept opaque so that -O3 cannot fold
// a walk over neighbouring words into addresses the original never names.
template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

}  // namespace

// 0x004B9080. Turns one of the eighteen channel bits on or off and then walks
// the low thirteen of them, telling whoever owns them what changed.
//
// The third argument is on the stack of every one of the twenty-eight call
// sites and is never read; it is kept here so that the frame the callers build
// still matches.
//
// The range test in the middle cannot fire: the arm it guards is reached only
// when the bit is below six, and it asks whether the bit is above ten. It is
// written out because it is what MSVC emitted; GCC folds it away again.
unsigned __attribute__((noipa,force_align_arg_pointer)) SoundChannelFlags::ApplyArguments(const volatile unsigned* words, unsigned eaxSeed) {
    void* owner = Global<void*>(NFS_AT(bss_00911FA8));
    if (owner == nullptr) {
        return eaxSeed;
    }
    const unsigned sound = Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask));
    if (sound == 0) return 0;
    const unsigned char ownerFlag = At<unsigned char>(owner, 0x28);
    const int bit = static_cast<int>(words[1]);
    const unsigned char enable = *reinterpret_cast<const volatile unsigned char*>(words);
    if (ownerFlag != 0u && enable == 0u && bit != 14 &&
        bit < 6 && bit > 10) {
        return (sound & 0xffffff00u) | ownerFlag;
    }

    auto& masks = Masks();
    const unsigned mask = *::nfs::Opaque(&masks.requested);
    const unsigned one = 1u << (static_cast<unsigned>(bit) & 31u);

    // Nothing to do when the bit already stands the way it is being asked to.
    if ((mask & one) != 0u && enable != 0u) {
        return one;
    }
    if ((mask & one) == 0u && enable == 0u) {
        return one;
    }

    const unsigned oldCollected = *::nfs::Opaque(&masks.collected);
    *::nfs::Opaque(&masks.previousRequested) = mask;
    *::nfs::Opaque(&masks.previousCollected) = oldCollected;

    const unsigned changed = enable != 0u ? (mask | one) : (mask & ~one);
    *::nfs::Opaque(&masks.requested) = changed;
    *::nfs::Opaque(&masks.collected) = 0u;

    // The eighteen words at 0x008EE570, one per bit, folded together for every
    // bit that stands. The original unrolls this six at a time.
    const unsigned* routingWords = reinterpret_cast<const unsigned*>(NFS_AT(data_008EE570));
    asm("" : "+r"(routingWords));
    unsigned collected = 0u;
    for (unsigned i = 0u; i < 18u; ++i) {
        if ((changed & (1u << i)) != 0u) {
            collected |= routingWords[i];
        }
    }
    *::nfs::Opaque(&masks.collected) = collected;

    unsigned reply = 0;
    for (unsigned i = 0u; i < 13u; ++i) {
        if (i != 0u) {
            owner = Global<void*>(NFS_AT(bss_00911FA8));
        }
        const unsigned previous = *::nfs::Opaque(&masks.previousCollected);
        const unsigned one_of_i = 1u << i;
        reply = collected ^ previous;
        if ((reply & one_of_i) == 0u) {
            continue;
        }
        void* channel = At<void*>(owner, 0x80);
        reply = reinterpret_cast<unsigned>(channel);
        if (channel == nullptr) {
            continue;
        }

        // Only the first three of the thirteen name a slot; the rest fall
        // through the compare chain and change nothing.
        void* entry = nullptr;
        if (i == 0u) {
            entry = At<void*>(channel, 0x18);
        } else if (i == 1u) {
            entry = At<void*>(channel, 0x14);
        } else if (i == 2u) {
            entry = At<void*>(channel, 0x1c);
        } else {
            continue;
        }
        reply = reinterpret_cast<unsigned>(entry);
        if (entry == nullptr) {
            continue;
        }

        void* handle = static_cast<unsigned char*>(entry) + 4;
        if ((collected & one_of_i) != 0u) {
            static_cast<SoundStreamBuffer*>(handle)->SetFlags0();
        } else {
            static_cast<SoundStreamBuffer*>(handle)->SetFlags1000();
        }

        // Both setters reach the same object, so the word is read again.
        collected = *::nfs::Opaque(&masks.collected);
    }
    return reply;
}

// Preserve the initial AL-only readiness read and lend the actual cdecl cells.
__attribute__((naked,noipa)) unsigned SoundChannelFlags::Apply(unsigned char, int, const void*) {
    asm volatile("movb " NFS_ASM_AT(data_008EE5BC, +0x0, 0x008ee5bc) ",%%al\n\ttest %%al,%%al\n\tjz 1f\n\t"
        "lea 4(%%esp),%%edx\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t1: ret"
        : : "i"(&SoundChannelFlags::ApplyArguments) : "memory");
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b9080, nfs::audio::SoundChannelFlags::Apply);
NFS_DIAGNOSTIC_CODE(0x004b9080, nfs::audio::SoundChannelFlags::Apply);
