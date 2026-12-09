#include "game/race/status/race_publication.h"
#include "game/race/status/race_status.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/legacy/speech_speechhashidmap.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib
namespace nfs::frontend {
int NFS_THISCALL SumBankAndQuery_590430(void* self, int pick);
}  // namespace nfs::frontend
namespace nfs::race {
void* NFS_THISCALL RecordAt_5dbed0(void* self, unsigned index);
}  // namespace nfs::race
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweep24 {
void* LowerBoundPair_4c70f0(void* first, void* last, void* key);
}  // namespace nfs::sweep24



// Four bodies that answer a question about one slot.  They share no call
// graph and no address band -- what they share is the shape: each takes an
// index or a key, walks one table, and answers a value or a "not there".
// They are together because a file per body would say less about any of them
// than the four of them say side by side.

namespace nfs::attrib {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x004CB270: search the sorted eight-byte records by their second word.
unsigned NFS_THISCALL SpeechHashIDMap::FindHash(const SpeechHashIDMap* self, unsigned id) {
    const volatile SpeechHashIDMap& table = *self;
    const unsigned count = table.count;
    unsigned char* const base = table.pairs;
    unsigned probe[2] = {0, id};

    void* const found = ::nfs::sweep24::LowerBoundPair_4c70f0(
        base, base + count * 8u, probe);

    // The native code reloads the base while keeping the original count.
    if (found == table.pairs + count * 8u || At<unsigned>(found, 0x04) != id) {
        return 0;
    }
    return At<unsigned>(found, 0x00);
}

// --------------------------------------------------------------- 0x005999F0
//
// thiscall, one stack argument, `ret 0x4`.
//
// A word of the object read by index, with two of the indices answered
// somewhere else entirely.  The original spells the test as `sub eax,8; je`
// followed by `dec eax; je`, so the two special indices are eight and nine and
// everything else -- including everything above nine -- falls through to the
// plain read.  There is no bound on the index: `mov eax,DWORD PTR [ecx+edx*4]`
// is all the default path is.
//
// Both special indices go to the same object: the word at +0x10 of whatever
// the global at 0x0091CF90 holds, advanced by 0x414.  Index eight is the sum
// of two queries put to it, and the order matters -- the original asks with
// one first and with zero second -- so the two answers are named before they
// are added rather than left to the order of evaluation.
//
// 0x00590430 is ours (nfs::frontend::SumBankAndQuery_590430) and is reached
// with CodeAt; total bounty uses the existing car database owner.
unsigned NFS_THISCALL CareerPursuitScores_GetValue(void* self, unsigned slot) {
    using QueryFn = int NFS_THISCALL(void* bank, int pick);

    if (slot == 8) {
        void* const bank =
            static_cast<unsigned char*>(
                At<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10)) + 0x414;
        const int first = ::nfs::Named<QueryFn>(&::nfs::frontend::SumBankAndQuery_590430)(bank, 1);
        const int second = ::nfs::Named<QueryFn>(&::nfs::frontend::SumBankAndQuery_590430)(bank, 0);
        return static_cast<unsigned>(first + second);
    }
    if (slot == 9) {
        void* const bank =
            static_cast<unsigned char*>(
                At<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10)) + 0x414;
        return static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::TotalBounty(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(bank)));
    }
    return At<unsigned>(self, slot * 4u);
}

// --------------------------------------------------------------- 0x0060DAE0
//
// cdecl, one stack argument, bare `ret`.
//
// Which of the owner's records resolves to the given value, counted from one;
// minus one when none of them does.  The owner is the value of the global at
// 0x0091E000.
//
// The walk is written the way the original writes it and not tightened: the
// count and owner are reloaded on every pass, for
// each of the two calls.  Both comparisons against the count are signed --
// `jle` on entry and `jl` at the foot -- so the count is taken as an int here
// even though the helper answers unsigned.
//
// Each record's first word is a key, and the key is turned into a value
// through the pair table at 0x0092FEB4 whose length is at 0x0092FEBC, by
// 0x005D51F0 (ours as nfs::stl::FindPairByKey_5d51f0).  A record whose key is
// zero, and a key the table does not hold, both count as the value zero -- so
// a caller asking for zero can match an empty record, which is the original's
// behaviour and not an oversight here.
int Game_GetRacerIndex(unsigned wanted) {
    using RecordAtFn = void* NFS_THISCALL(void* owner, unsigned index);
    using FindFn = void*(const void* first, const void* last, unsigned key);

    if (::nfs::race::RaceStatus::ReadRacerCount(
            Global<::nfs::race::RaceStatus*>(::nfs::race::PublishedRaceStatus::Address())) <= 0) {
        return -1;
    }

    int index = 0;
    for (;;) {
        void* const record = ::nfs::Named<RecordAtFn>(&::nfs::race::RecordAt_5dbed0)(
            Global<void*>(::nfs::race::PublishedRaceStatus::Address()), static_cast<unsigned>(index));
        const unsigned key = At<unsigned>(record, 0x00);

        unsigned value = 0;
        if (key != 0) {
            const unsigned length = Global<unsigned>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C)));
            const unsigned char* const first =
                Global<const unsigned char*>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, field_04)));
            void* const hit = ::nfs::Named<FindFn>(&::nfs::stl::FindPairByKey_5d51f0)(
                first, first + length * 8u, key);
            if (hit != nullptr) {
                value = At<unsigned>(hit, 0x04);
            }
        }

        if (value == wanted) {
            return index + 1;
        }

        ++index;
        if (index >= ::nfs::race::RaceStatus::ReadRacerCount(
                Global<::nfs::race::RaceStatus*>(::nfs::race::PublishedRaceStatus::Address()))) {
            return -1;
        }
    }
}

// --------------------------------------------------------------- 0x0066C9A0
//
// cdecl, one stack argument, bare `ret`.
//
// Two elements of one attribute array, asked for by the same key with index
// zero and index one, and the answer is whether they describe a rising span
// that ends above zero.  The key 0xAACBE2E7 is not in the name table, so it is
// left as the number it is.
//
// The first element is read before the second is asked for, because that is
// the order the original reads it in and because the array may be moved by the
// second lookup.  The original keeps it as a word in a stack slot and pushes
// it back onto the register stack afterwards; the bits are the same either
// way, and it is written here as the float it is used as.
//
// Both comparisons are read off their masks rather than guessed:
//
//   * 0x0066C9EE is `test ah,0x5` with `jp`.  C0 and C2 put "greater",
//     "equal" and "unordered" on one parity, so only a strict ordered
//     less-than falls through -- `first < second`, false on a NaN;
//   * 0x0066C9FB is `test ah,0x41` with `jne`.  C3 and C0 are both clear only
//     for "greater", so anything else -- including a NaN -- answers zero:
//     `second > 0.0f`.
//
// The zero is the cell at 0x00890968, read where the original reads it.
int IsRisingSpan_66c9a0(void* collection) {
    using DefaultValueFn = void*(unsigned width);

    void* low = static_cast<const CollectionHandle*>(collection)->ValuePointer(0xaacbe2e7u, 0);
    if (low == nullptr) {
        low = ::nfs::Named<DefaultValueFn>(&::nfs::attrib::DefaultValuePtr)(4);
    }
    const float first = *static_cast<const float*>(low);

    void* high = static_cast<const CollectionHandle*>(collection)->ValuePointer(0xaacbe2e7u, 1);
    if (high == nullptr) {
        high = ::nfs::Named<DefaultValueFn>(&::nfs::attrib::DefaultValuePtr)(4);
    }
    const float second = *static_cast<const float*>(high);

    if (!(first < second)) {
        return 0;
    }
    return second > Global<const float>(NFS_AT(sharedFloatZero)) ? 1 : 0;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x004cb270, nfs::attrib::SpeechHashIDMap::FindHash);
NFS_DIAGNOSTIC_CODE(0x004cb270, nfs::attrib::SpeechHashIDMap::FindHash);
NFS_BIND_CODE(0x005999f0, nfs::attrib::CareerPursuitScores_GetValue);
NFS_DIAGNOSTIC_CODE(0x005999f0, nfs::attrib::CareerPursuitScores_GetValue);
NFS_BIND_CODE(0x0060dae0, nfs::attrib::Game_GetRacerIndex);
NFS_DIAGNOSTIC_CODE(0x0060dae0, nfs::attrib::Game_GetRacerIndex);
NFS_BIND_CODE(0x0066c9a0, nfs::attrib::IsRisingSpan_66c9a0);
NFS_DIAGNOSTIC_CODE(0x0066c9a0, nfs::attrib::IsRisingSpan_66c9a0);

namespace nfs::attrib {

unsigned NFS_THISCALL ReadEmbeddedPursuitScore(void* owner, unsigned slot) {
    return CareerPursuitScores_GetValue(static_cast<char*>(owner) + 0xb44, slot);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0050e060, nfs::attrib::ReadEmbeddedPursuitScore);
NFS_DIAGNOSTIC_CODE(0x0050e060, nfs::attrib::ReadEmbeddedPursuitScore);
