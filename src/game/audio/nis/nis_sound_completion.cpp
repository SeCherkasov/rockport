#include "game/audio/nis/sound_channel_flags.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/nis/nis_sound_service.h"
#include "game/audio/streams/sfxobj_nisstream.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void* NFS_STDCALL Lookup_4aeaa0(unsigned key);
}  // namespace nfs::audio


// 0x004C1C60 -- the four channel flags a non-interactive sequence takes and
// the tear-down that gives them back. cdecl, bare `ret`, no arguments; the one
// caller is NISActivity::~NISActivity (0x006FCE10).
//
// The body is four inlined copies of ApplyChannelFlag (0x004B9080, restored as
// SoundChannelFlags::Apply in audio/nis/sound_channel_flags.cpp) with
// the enable argument nailed to nought and the bit to 6, 7, 9 and 10. MSVC
// folded the copies out of a loop it could see the bounds of, and what the
// folding removes is worth naming, because otherwise the copies look like four
// different pieces of code:
//
//   * the head guard of the helper -- the one that asks for a bit below six
//     and above ten at the same time -- cannot fire and is gone;
//   * the "already the way it is being asked to" pair collapses to a single
//     test of the bit, because a clear of a bit that already stands clear is
//     the half of the pair that survives;
//   * the shift by the bit becomes the constant mask.
//
// What is left in each copy is the helper verbatim: publish the old flag word
// and the old collected word, drop the bit, fold the eighteen table words at
// 0x008EE570 back together for whatever still stands, and then walk the low
// thirteen bits telling their owners which way each one moved. Only the first
// three of the thirteen name a slot; the rest fall out of the compare chain.
//
// The readiness byte at 0x008EE5BC is asked again between every pair of
// copies, so a shutdown that lands in the middle stops there. That is why the
// four are written out below rather than looped: the original re-reads it, and
// the loop would have to as well.

namespace nfs::audio {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// A read of a fixed address of the game, kept opaque so that -O3 cannot fold
// a walk over neighbouring words into addresses the original never names.
template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

// 0x004AEAA0, `ret 4`: the packed-key lookup, restored as
// nfs::audio::Lookup_4aeaa0.
using LookupFn = void* NFS_STDCALL(unsigned key);

// The four copies are the same code with one constant changed, so the body is
// written once and forced open at each of the four sites. A real call here
// would be a helper the original does not have.
template <unsigned Bit>
__attribute__((always_inline)) inline void DropChannelFlag(unsigned& reply) {
    reply = Global<unsigned>(NFS_AT(bss_00911FA8));
    if (reply == 0) {
        return;
    }
    reply = Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask));
    if (reply == 0) {
        return;
    }

    auto& masks = SoundChannelFlags::Masks();
    const unsigned mask = *::nfs::Opaque(&masks.requested);
    reply = mask;
    constexpr unsigned kOne = 1u << Bit;
    if ((mask & kOne) == 0u) {
        return;
    }

    const unsigned oldCollected = *::nfs::Opaque(&masks.collected);
    *::nfs::Opaque(&masks.previousRequested) = mask;
    *::nfs::Opaque(&masks.previousCollected) = oldCollected;

    const unsigned changed = mask & ~kOne;
    *::nfs::Opaque(&masks.requested) = changed;
    *::nfs::Opaque(&masks.collected) = 0u;

    const unsigned* words = reinterpret_cast<const unsigned*>(NFS_AT(data_008EE570));
    asm("" : "+r"(words));
    unsigned collected = 0u;
    for (unsigned i = 0u; i < 18u; ++i) {
        if ((changed & (1u << i)) != 0u) {
            collected |= words[i];
        }
    }
    *::nfs::Opaque(&masks.collected) = collected;

    for (unsigned i = 0u; i < 13u; ++i) {
        // The two setters reach the same object, so the word is read again at
        // the top of every turn but the first.
        if (i != 0u) {
            collected = *::nfs::Opaque(&masks.collected);
        }
        const unsigned one_of_i = 1u << i;
        const unsigned previous = *::nfs::Opaque(&masks.previousCollected);
        reply = collected ^ previous;
        if ((reply & one_of_i) == 0u) {
            continue;
        }

        void* const channel = At<void*>(Global<void*>(NFS_AT(bss_00911FA8)), 0x80);
        reply = reinterpret_cast<unsigned>(channel);
        if (channel == nullptr) {
            continue;
        }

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

        void* const handle = static_cast<unsigned char*>(entry) + 4;
        if ((collected & one_of_i) != 0u) {
            reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(handle)->SetFlags0();
        } else {
            reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(handle)->SetFlags1000();
        }
    }
}

}  // namespace

unsigned __attribute__((noipa,force_align_arg_pointer)) NISSoundService::FinishSequenceBody() {
    unsigned reply;
    // 0x004C1C7A. The lookup answers null for a key it does not know and the
    // original hands the answer straight on without asking; the record behind
    // 0x40000050 exists for as long as the mixer does.
    void* const record = ::nfs::Named<LookupFn>(&::nfs::audio::Lookup_4aeaa0)(0x40000050u);
    reply = reinterpret_cast<unsigned>(SFXObj_NISStream::FinishRequest(static_cast<SFXObj_NISStream*>(record)));

    reply = (reply & 0xffffff00u) | Global<unsigned char>(NFS_AT(data_008EE5BC));
    if ((reply & 0xffu) == 0u) {
        return reply;
    }
    DropChannelFlag<6>(reply);

    reply = (reply & 0xffffff00u) | Global<unsigned char>(NFS_AT(data_008EE5BC));
    if ((reply & 0xffu) == 0u) {
        return reply;
    }
    DropChannelFlag<7>(reply);

    reply = (reply & 0xffffff00u) | Global<unsigned char>(NFS_AT(data_008EE5BC));
    if ((reply & 0xffu) == 0u) {
        return reply;
    }
    DropChannelFlag<9>(reply);

    reply = (reply & 0xffffff00u) | Global<unsigned char>(NFS_AT(data_008EE5BC));
    if ((reply & 0xffu) == 0u) {
        return reply;
    }
    DropChannelFlag<10>(reply);
    return reply;
}

// Native ECX is unread. Keep it live on the two early gate returns.
__attribute__((naked,noipa)) unsigned NFS_THISCALL NISSoundService::FinishSequence(void*) {
    asm volatile("movl " NFS_ASM_AT(data_008F86F8, +0x0, 0x008f86f8) ",%%eax\n\ttest %%eax,%%eax\n\tjz 1f\n\t"
        "movl " NFS_ASM_AT(data_008F86FC, +0x0, 0x008f86fc) ",%%eax\n\ttest %%eax,%%eax\n\tjz 1f\n\t"
        "jmp %P0\n\t1: ret" : : "i"(&FinishSequenceBody) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004c1c60, nfs::audio::NISSoundService::FinishSequence);
NFS_DIAGNOSTIC_CODE(0x004c1c60, nfs::audio::NISSoundService::FinishSequence);
