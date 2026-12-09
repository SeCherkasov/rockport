#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/pursuit_speech_catalog.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
bool MapIdToFlagBit_7018c0(int id, unsigned* word, unsigned* bit);
}  // namespace nfs::audio
namespace nfs::math {
unsigned RandomBelow(unsigned bound);
}  // namespace nfs::math
namespace nfs::nis {
unsigned NFS_THISCALL Sink_717190(void* self);
}  // namespace nfs::nis
namespace nfs::sweep28 {
void* NFS_THISCALL PickHighest_7082f0(void* self, char accept_flagged);
}  // namespace nfs::sweep28



// EmitDispPursuitEscalation, zSpeech.obj.

namespace nfs::sweepK {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// `mov eax,[obj] / call [eax+N]` with the object left in ecx: a real vtable,
// two dereferences deep, so the object goes in ecx and the slot is thiscall.
template <class Fn>
inline Fn* VSlot(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn**>(table + offset);
}


inline unsigned Sink(unsigned size, const void* record, unsigned descriptor,
                     unsigned tag, void* owner) {
    return reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        size, reinterpret_cast<const void*>(record),
        static_cast<unsigned>(descriptor), static_cast<unsigned>(tag), reinterpret_cast<void*>(owner)));
}

// The pursuit context, a pointer held at 0x00993CC8. Some of the originals
// test it for null before dereferencing it and some do not; the difference is
// kept as it stands, because a body that dereferences a null here is a body
// that only runs when the pointer is live.
inline unsigned char* Context() {
    return *reinterpret_cast<unsigned char**>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
}

// `mov eax,[ctx+0x54] / shr eax,0xb / test al,1`: bit eleven of the dword at
// +0x54, handed over as one or two.
inline unsigned Bit11(unsigned char* context) {
    return ((At<unsigned>(context, 0x54) >> 11) & 1u) + 1u;
}

// Five of ours, called by address rather than by name so that turning one off
// in nfsmw_decomp.cfg turns it off for these callers too:
//
//   0x0045DA30  math/random.cpp     RandomBelow, cdecl, answers < its argument
//   0x0045DA70  math/random.cpp     RandomScaled, cdecl, answer left in st(0)
//   0x007005B0  SmallEnumLookup, stdcall, `ret 0x4`
//   0x00701540  audio/decoderange.cpp DecodeRange, cdecl, two out-words
//   0x007018C0  audio/mapidtoflagbit.cpp  MapIdToFlagBit, cdecl, two out-words
//   0x0070E570 audio/releasevectortable.cpp ReleaseVectorTable, cdecl, no args
//   0x00707190/0x007082F0/0x00701510 -- see their uses below
using RandomBelowFn = unsigned(unsigned limit);
// 0x007018C0 answers a word and a bit for an integer identifier. Its own
// definition -- audio/mapidtoflagbit.cpp, MapIdToFlagBit_7018c0 -- reads
// `bool(int, unsigned*, unsigned*)`, and the fields fed to it below are
// integers to the originals too: 0x007171F6 range-checks the very same +0x1A8
// with `jle` and `jge` before handing it over.
using DescribeFn = bool(int id, unsigned* word, unsigned* bit);

inline unsigned RandomBelow(unsigned limit) {
    return ::nfs::Named<RandomBelowFn>(&::nfs::math::RandomBelow)(limit);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x007171E0  "AnytimeEvents_DispPursuitEscalation". thiscall, bare `ret`, no
// stack arguments; one caller, 0x0071A3D0. Seven dwords.
//
// The body refuses in three ways. A null context leaves eax at the null it
// just read. A count at +0x1A8 outside 1..0x50, or a zero at +0x1A4, sends it
// to 0x00717190 instead -- that one is ours (nis/sinkfeeders.cpp) and it is a
// feeder of the same sink, so this is a report of a different kind and not an
// early exit.
//
// Two switches, both read out of the image:
//
//   0x007173A0, on the value the highest-ranked unit answers from slot +0x34
//   less one: 1->1, 2->4, 4->2, 8->8 and everything else 0x10;
//   0x007173C0 through the index bytes at 0x007173D4, on the kind at +0x24 of
//   the object at +0x204 less three: 3->0x10, 4->1, 5,8,9,13->8, 6,14->2,
//   7,11,12->4, everything else 1.
//
// The two out-words come from the three descriptors at +0x1C8, +0x1A8 and
// +0x1B0, tried in that order until 0x007018C0 recognises one; the original
// leaves them uninitialised when none does, and they are cleared here. Beside
// them lie three identifiers at +0x1C4, +0x1A4 and +0x1AC, tried in the same
// order, with a random bit out of the low four when all three are zero. Note
// that the record carries the second out-word ahead of the first.
unsigned NFS_THISCALL EmitDispPursuitEscalation_7171e0(void* self) {
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }

    const int count = At<int>(context, 0x1a8);
    if (count <= 0 || count >= 0x51 || At<unsigned>(context, 0x1a4) == 0) {
        return ::nfs::Named<unsigned NFS_THISCALL(void*)>(&::nfs::nis::Sink_717190)(self);
    }

    unsigned record[7];
    record[0] = At<unsigned>(self, 0x0c);

    // 0x007082F0 is ours (audio/pickhighest.cpp PickHighest): thiscall on the
    // context, `ret 0x4`, answers the unit or null.
    void* const unit =
        ::nfs::Named<void* NFS_THISCALL(void*, char)>(&::nfs::sweep28::PickHighest_7082f0)(context, 1);
    record[1] = 0x10;
    if (unit != nullptr) {
        const unsigned kind =
            VSlot<unsigned NFS_THISCALL(void*)>(unit, 0x34)(unit) - 1u;
        static const unsigned kTactic[8] = {1u,    4u,    0x10u, 2u,
                                            0x10u, 0x10u, 0x10u, 8u};
        if (kind <= 7u) {
            record[1] = kTactic[kind];
        }
    }

    void* const stage = At<void*>(context, 0x204);
    const unsigned which = (stage != nullptr ? At<unsigned>(stage, 0x24) : 0u) - 3u;
    record[2] = 1;
    if (which <= 0xbu) {
        static const unsigned char kIndex[12] = {0, 4, 1, 2, 3, 1,
                                                 1, 1, 3, 3, 1, 2};
        static const unsigned kStage[5] = {0x10u, 8u, 2u, 4u, 1u};
        record[2] = kStage[kIndex[which]];
    }

    record[3] = Bit11(context);

    unsigned first = 0;
    unsigned second = 0;
    if (!::nfs::Named<DescribeFn>(&::nfs::audio::MapIdToFlagBit_7018c0)(At<int>(context, 0x1c8), &first,
                                                &second) &&
        !::nfs::Named<DescribeFn>(&::nfs::audio::MapIdToFlagBit_7018c0)(At<int>(context, 0x1a8), &first,
                                                &second)) {
        ::nfs::Named<DescribeFn>(&::nfs::audio::MapIdToFlagBit_7018c0)(At<int>(context, 0x1b0), &first,
                                               &second);
    }
    record[5] = second;
    record[6] = first;

    unsigned tag = At<unsigned>(context, 0x1c4);
    if (tag == 0) {
        tag = At<unsigned>(context, 0x1a4);
    }
    if (tag == 0) {
        tag = At<unsigned>(context, 0x1ac);
    }
    if (tag == 0) {
        tag = 1u << RandomBelow(4);
    }
    record[4] = tag;

    return Sink(0x1c, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_DispPursuitEscalation)), NFS_AT_INT(bss_00992680), self);
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x007171e0, nfs::sweepK::EmitDispPursuitEscalation_7171e0);
NFS_DIAGNOSTIC_CODE(0x007171e0, nfs::sweepK::EmitDispPursuitEscalation_7171e0);
