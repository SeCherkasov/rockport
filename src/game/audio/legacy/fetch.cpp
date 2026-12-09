#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/speech_cache_owner.h"
#include "game/memory/byte_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/speech/speech_cache_slot.h"
#include "game/audio/speech/speech_cache.h"
#include "game/audio/speech/speech_speechsampledata.h"
#include "game/attrib/instances/attrib.h"
#include "game/audio/legacy/soundai.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL Reserve_7029c0(void* self, unsigned capacity);
void NFS_THISCALL Speech_Observer_Observe(void* self, int key, int extra, float value);
}  // namespace nfs::audio
namespace nfs::sweep28 {
unsigned NFS_THISCALL SlotFind_705980(void* self, unsigned key0, unsigned key1);
}  // namespace nfs::sweep28
namespace nfs::sweep29 {
long long NFS_STDCALL InterleaveBits_6fff90(int first, int second);
}  // namespace nfs::sweep29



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


// ---------------------------------------------------------------------------
// 0x007132A0, 107 bytes. thiscall, `ret 0x4`, the word unused. The record
// at +0x208, when present, gets 0x90 in its flags (+0x24), and before that
// -- when none of 0x40000, 0x80 and 0x08 is set -- the tick in +0x14 and
// 0x40000. The closest cop (0x00708390 with 1 and 1) and the observer at
// +0x204, both present, are observed under key 0x0E (0x007131C0) with the
// cop's slot +0x30 and 1.0.
void NFS_THISCALL Note_7132a0(void* self, unsigned) {
    unsigned char* const record = At<unsigned char*>(self, 0x208);
    if (record != nullptr) {
        const unsigned flags = At<unsigned>(record, 0x24);
        if ((flags & 0x40000u) == 0u && (flags & 0x88u) == 0u) {
            At<unsigned>(record, 0x14) =
                *reinterpret_cast<const unsigned*>(NFS_AT(publishedWorldClockTicks));
            At<unsigned>(record, 0x24) |= 0x40000u;
        }
        At<unsigned>(record, 0x24) |= 0x90u;
    }
    void* const cop = ::nfs::audio::SoundAI::FindClosestCop(self, 1, 1);
    void* const observer = At<void*>(self, 0x204);
    if (observer != nullptr && cop != nullptr) {
        using IdFn = int NFS_THISCALL(void* self);
        using ObserveFn = void NFS_THISCALL(void* self, int key, int extra,
                                            float value);
        const int id = Slot<IdFn>(cop, 0x30)(cop);
        ::nfs::Named<ObserveFn>(&::nfs::audio::Speech_Observer_Observe)(At<void*>(self, 0x204), 0xe,
                                              id, 1.0f);
    }
}
namespace {

using KindFn = int NFS_THISCALL(void* self);
using SetKindFn = void NFS_THISCALL(void* self, int kind);
using PlainFn = void NFS_THISCALL(void* self);

bool IsKind(void* object, int kind) {
    return Slot<KindFn>(object, 0x30)(object) == kind;
}

// Filed at +0xDC unless already there; under state 2 at +0x138 the cop's
// slot +0x128 is told.
void Adopt(void* self, void* cop) {
    if (At<void*>(self, 0xdc) == cop) {
        return;
    }
    const bool engaged = At<int>(self, 0x138) == 2;
    At<void*>(self, 0xdc) = cop;
    if (engaged) {
        Slot<PlainFn>(cop, 0x128)(cop);
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00713310, 550 bytes. thiscall, `ret 0x4`. A cop of the same kind (slot
// +0x30) as the one at +0xDC is taken at once. One whose slot +0x60 answers
// and whose kind is 5, 4, 3, 2 or 9 is adopted. Otherwise its key (slot
// +0x28) is looked up in the map at +0x58 (0x004CCA50); none answers 0.
// When a pursuer of kind 5, 4, 3 or 9 is found among the eight-byte entries
// at +0x5C, the found object and that pursuer swap kinds (slot +0x44);
// failing that the cop draws kind 3, 4 or 5 from bRandom (0x0045DA30), its
// kind leaves the word array at +0x6C, and the held cop's kind is noted at
// 0x009922C8 (0x00712B70). Every path past the lookup answers 1.
unsigned char NFS_THISCALL Assign_713310(void* self, void* cop) {
    auto* const soundai = static_cast<::nfs::audio::SoundAI*>(self);
    void* const current = soundai->field_dc;
    if (current != nullptr && cop != nullptr) {
        const int held = Slot<KindFn>(current, 0x30)(current);
        if (held == Slot<KindFn>(cop, 0x30)(cop)) {
            return 1;
        }
    }
    using FlagFn = unsigned char NFS_THISCALL(void* self);
    if (Slot<FlagFn>(cop, 0x60)(cop) != 0 &&
        (IsKind(cop, 5) || IsKind(cop, 4) || IsKind(cop, 3) ||
         IsKind(cop, 2) || IsKind(cop, 9))) {
        Adopt(self, cop);
        return 1;
    }
    using KeyFn = unsigned NFS_THISCALL(void* self);
    using FindFn = void* NFS_THISCALL(void* self, unsigned key);
    const unsigned key = Slot<KeyFn>(cop, 0x28)(cop);
    unsigned char* const base = static_cast<unsigned char*>(self);
    void* const found = ::nfs::CodeAt<FindFn>(0x004cca50u)(base + 0x58, key);
    if (found == nullptr) {
        return 0;
    }
    unsigned char* entry = soundai->field_5c;
    while (entry != soundai->field_60) {
        void* const other = At<void*>(entry, 0x4);
        if (IsKind(other, 5) || IsKind(other, 4) || IsKind(other, 3) ||
            IsKind(other, 9)) {
            break;
        }
        entry += 8;
    }
    if (entry != soundai->field_60) {
        const int kind = Slot<KindFn>(found, 0x30)(found);
        void* const other = At<void*>(entry, 0x4);
        Slot<SetKindFn>(found, 0x44)(found, Slot<KindFn>(other, 0x30)(other));
        void* const again = At<void*>(entry, 0x4);
        Slot<SetKindFn>(again, 0x44)(again, kind);
        Adopt(self, cop);
        return 1;
    }
    using RandomFn = unsigned (int range);
    switch (::nfs::CodeAt<RandomFn>(0x0045da30u)(3)) {
    case 0:
        Slot<SetKindFn>(cop, 0x44)(cop, 3);
        break;
    case 1:
        Slot<SetKindFn>(cop, 0x44)(cop, 4);
        break;
    case 2:
        Slot<SetKindFn>(cop, 0x44)(cop, 5);
        break;
    default:
        Slot<SetKindFn>(cop, 0x44)(cop, 3);
        break;
    }
    for (int* word = soundai->field_6c; word != At<int*>(self, 0x70);
         ++word) {
        if (*word == Slot<KindFn>(cop, 0x30)(cop)) {
            int* const next = word + 1;
            const unsigned bytes = static_cast<unsigned>(
                (reinterpret_cast<unsigned char*>(At<int*>(self, 0x70)) -
                 reinterpret_cast<unsigned char*>(next)) >> 2) << 2;
            ::nfs::memory::Copy(word, next, bytes);
            At<int*>(self, 0x70) -= 1;
            break;
        }
    }
    Adopt(self, cop);
    void* const held = soundai->field_dc;
    using NoteFn = void NFS_THISCALL(void* owner, int value);
    ::nfs::CodeAt<NoteFn>(0x00712b70u)(&::nfs::audio::SharedSpeechCache(),
                                       Slot<KindFn>(held, 0x30)(held));
    return 1;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x007132a0, nfs::audio::Note_7132a0);
NFS_DIAGNOSTIC_CODE(0x007132a0, nfs::audio::Note_7132a0);
NFS_BIND_CODE(0x00713310, nfs::audio::Assign_713310);
NFS_DIAGNOSTIC_CODE(0x00713310, nfs::audio::Assign_713310);
