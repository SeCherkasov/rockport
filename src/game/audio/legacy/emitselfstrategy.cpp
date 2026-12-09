#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/pursuit_speech_catalog.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/nis/eaxcop.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double RandomScaled(float scale);
unsigned RandomBelow(unsigned bound);
}  // namespace nfs::math
namespace nfs::nis {
}  // namespace nfs::nis



// EmitSelfStrategy, zSpeech.obj.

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

// Five of ours, called by address rather than by name so that turning one off
// in nfsmw_decomp.cfg turns it off for these callers too:
//
//   0x0045DA30  math/random.cpp     RandomBelow, cdecl, answers < its argument
//   0x0045DA70  math/random.cpp     RandomScaled, cdecl, answer left in st(0)
//   0x007005B0  SmallEnumLookup, stdcall, `ret 0x4`
//   0x00701540  audio/decoderange.cpp DecodeRange, cdecl, two out-words
//   0x007018C0  audio/mapidtoflagbit.cpp  MapIdToFlagBit, cdecl, two out-words
//   0x0070E570  audio/releasevectortable.cpp  ReleaseVectorTable, cdecl, no args
//   0x00707190/0x007082F0/0x00701510 -- see their uses below
using RandomBelowFn = unsigned(unsigned limit);
using RandomScaledFn = long double(float upperBound);

inline unsigned RandomBelow(unsigned limit) {
    return ::nfs::Named<RandomBelowFn>(&::nfs::math::RandomBelow)(limit);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00718450  "Setup_SelfStrategy". thiscall, `ret 0x4`, slot 166 of
// 0x008B1D98. Three dwords.
//
// A switch on the argument less one, read out of the image at 0x00718528:
// case 0 draws a number below four and answers 0x20, 0x40, 0x10 or 8; cases 1,
// 2 and 5 toss a coin -- `RandomScaled(1.0f) > 0.5f` -- for two or four; cases
// 3 and 4 and everything outside 1..6 report nothing at all.
//
// The context is tested for null and for a non-zero word at +0x1D4, and slot
// +0x78 is asked only on the paths that do report.
unsigned NFS_THISCALL EmitSelfStrategy_718450(void* self, unsigned reason) {
    auto* const cop = static_cast<::nfs::nis::EAXCop*>(self);
    unsigned char* const context = Context();
    if (context == nullptr || At<unsigned>(context, 0x1d4) != 0) {
        return 0;
    }

    unsigned strategy;
    switch (reason) {
        case 1: {
            const unsigned draw = RandomBelow(4);
            if (draw == 0) {
                strategy = 0x20;
            } else if (draw == 1) {
                strategy = 0x40;
            } else if (draw == 2) {
                strategy = 0x10;
            } else {
                strategy = 8;
            }
            break;
        }
        case 2:
        case 3:
        case 6:
            strategy =
                ::nfs::Named<RandomScaledFn>(&::nfs::math::RandomScaled)(1.0f) > 0.5f ? 2u
                                                                        : 4u;
            break;
        default:
            return 0;
    }

    unsigned record[3];
    record[2] = strategy;
    record[1] = VSlot<unsigned NFS_THISCALL(void*)>(self, 0x78)(self);
    record[0] = cop->field_c;
    return Sink(0xc, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_SelfStrategy)), NFS_AT_INT(bss_00992644), self);
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x00718450, nfs::sweepK::EmitSelfStrategy_718450);
NFS_DIAGNOSTIC_CODE(0x00718450, nfs::sweepK::EmitSelfStrategy_718450);
