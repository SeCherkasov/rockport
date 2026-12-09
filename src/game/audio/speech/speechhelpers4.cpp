#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/pursuit_speech_catalog.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "game/audio/speech/speech_controller.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/audio/speech/pursuit_speech_flow.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
bool CopSpeechFree_7040c0();
bool MapIdToFlagBit_7018c0(int id, unsigned* word, unsigned* bit);
unsigned NFS_THISCALL Forward_717500(void* self);
unsigned char NFS_THISCALL Assign_713310(void* self, void* cop);
}  // namespace nfs::audio
namespace nfs::math {
unsigned RandomBelow(unsigned bound);
}  // namespace nfs::math
namespace nfs::sweep28 {
}  // namespace nfs::sweep28



// Draw, EmitDisp911Report and others, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

}  // namespace nfs::audio

namespace nfs::sweepK {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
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
// 0x00717560  "AnytimeEvents_Disp911Report". thiscall, `ret 0x4`; one caller,
// 0x0071F6E0. Eight dwords, the fourth a bare constant one.
//
// The three descriptors and the three identifiers are the same pair of chains
// as 0x007171E0 and 0x00717420. What is new is the last field: a switch on the
// first out-word (table 0x007176B0, on the word less one) giving 1, 4, 0x10,
// 4, 0x10, 0x10, 0x10, 2 and 0x10 for anything outside, and then a one-in-
// three chance -- `RandomBelow(3) == 2` -- of 0x10 regardless.
//
// The original uses its own incoming argument slot as the out-word: it has
// already copied the argument into the record by then, and the slot is dead.
// A local says the same thing.
unsigned NFS_THISCALL EmitDisp911Report_717560(void* self, unsigned subject) {
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }

    unsigned record[8];
    record[0] = At<unsigned>(self, 0x0c);
    record[1] = subject;
    record[2] = Bit11(context);
    record[3] = 1;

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

    static const unsigned kSource[8] = {1u, 4u, 0x10u, 4u, 0x10u, 0x10u, 0x10u,
                                        2u};
    const unsigned index = first - 1u;
    record[7] = index <= 7u ? kSource[index] : 0x10u;
    if (RandomBelow(3) == 2) {
        record[7] = 0x10;
    }

    return Sink(0x20, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_Disp911Report)), NFS_AT_INT(bss_00992324), self);
}

}  // namespace nfs::sweepK

namespace nfs::audio {


}  // namespace nfs::audio

NFS_BIND_CODE(0x00717560, nfs::sweepK::EmitDisp911Report_717560);
NFS_DIAGNOSTIC_CODE(0x00717560, nfs::sweepK::EmitDisp911Report_717560);
