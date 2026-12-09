#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_vault.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/parameters/race_parameters.h"
#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/race/racers/gracerinfo.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Three readers of the race object that live side by side at the end of the
// 0x005FFFD0..0x00600532 band.
//
// The first two walk the same table and differ in one comparison; the third
// shares nothing with them but the object it reads through, and is here
// because it is the next body along and too small for a file of its own.
//
// The table is the one the race keeps at +0x19BC of itself: rows of 0x40
// bytes, one row per lap, and the caller's only argument picks the column
// inside a row.  Row zero is the seed of the walk, and the rows after it start
// at +0x19FC -- which is +0x19BC plus one row -- so the stride and the base
// agree.  How many rows there are is asked again on every pass, and the answer
// comes from the race's own attributes: the key 0x0EBDC165 resolves in the
// name table to `NumLaps`, which is what makes the shape of the table certain
// rather than guessed.
//
// The count has a short way round the database.  When the object at +0x04 of
// the race is there, the count is the byte at +0x28 of it and the attribute is
// never asked for -- the same override readers.cpp describes for its fourth
// shape, except that here the answer is a whole byte rather than one bit.
// When it is not there, the two blocks at +0x0C and +0x10 are brought up to
// date first, exactly as readers.cpp does, and only then is the attribute
// read.
//
// Both walks skip a candidate that is not strictly above zero, and both are
// written so that an unordered comparison goes the way the original's flag
// test sends it.  Every test in both bodies is `test ah,0x41` followed by
// `jne`, which is a plain jump on ZF: the branch is taken unless the C3 and C0
// bits are both clear, and both clear is "greater" alone.  So each test is a
// plain `>` in C++, false on a NaN, and a NaN candidate is skipped rather than
// taken -- which is what the original does.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x005FA780 -- the loader a stale block is handed to, with the object at
// 0x0091E00C as its own.  Not restored; thiscall, one stack argument,
// `ret 0x4`.


inline void Reload(GameplayVault* block) {
    void* const loader = ::nfs::attrib::GameplayManager::Current();
    static_cast<::nfs::attrib::GameplayManager*>(loader)->LoadVault(
            block);
}

// Both blocks brought up to date.  Absent is left alone; present and stale --
// first word nought -- is taken back to the loader.  Neither answer is looked
// at.
inline void MakeBlocksCurrent(void* self) {
    if (::nfs::attrib::GameplayVault* const first = At<::nfs::attrib::GameplayVault*>(self, 0x0cu)) {
        if (first->image == nullptr) { Reload(first); }
    }
    if (::nfs::attrib::GameplayVault* const second = At<::nfs::attrib::GameplayVault*>(self, 0x10u)) {
        if (second->image == nullptr) { Reload(second); }
    }
}

// How many rows the table has.  `movzx eax, BYTE PTR [eax+0x28]` on the short
// way round, and the whole word the attribute names on the long one; the
// comparison against the row index is signed on both, so the answer is signed
// here too.
inline int RowCount(void* race) {
    if (void* const override_of = At<void*>(race, 0x04u)) {
        return At<unsigned char>(override_of, 0x28u);
    }
    MakeBlocksCurrent(race);
    void* value = GetValuePtr(At<void*>(race, 0x08u), 0x0ebdc165u, 0);
    if (value == nullptr) { value = DefaultValuePtr(4); }
    return *static_cast<const int*>(value);
}

// 0x005FCD80, ours now (readers.cpp, ReadFloat_5fcd80) -- CodeAt, not
// OriginalAt.  Thiscall, no stack arguments, and the original ends on
// `fld DWORD PTR [eax]`, so what comes back is a float and not a wider value.

}  // namespace

// 0x005FFFD0, thiscall, one stack argument, `ret 0x4`.
//
// The smallest value strictly above zero in one column of the lap table, or
// row zero's value when no later row beats it.  The seed is row zero, taken
// before the walk and never guarded: it is the answer when the count is one
// or less, and it is the answer even when it is itself zero or negative.
//
// The walk starts at row one and stops when the index reaches the count.  The
// count is re-read on every pass, and so is the race object at +0x1968 that it
// is read through -- the original jumps back to 0x005FFFF1, which is the load
// of that object, not to the head of the compare.  Reproducing that matters:
// bringing the blocks up to date has a side effect on the object, and the
// attribute can answer differently after it.
float NFS_THISCALL SmallestPositiveOverLaps_5fffd0(void* self, unsigned column) {
    float best = At<float>(self, 0x19bcu + column * 4u);

    int row = 1;
    unsigned char* candidate =
        static_cast<unsigned char*>(self) + 0x19fcu + column * 4u;

    for (;;) {
        if (row >= RowCount(At<void*>(self, 0x1968u))) { break; }

        const float value = *reinterpret_cast<const float*>(candidate);
        if (value > 0.0f && value < best) { best = value; }

        ++row;
        candidate += 0x40u;
    }

    return best;
}

// 0x006000A0, thiscall, one stack argument, `ret 0x4`.
//
// The twin of the body above, byte for byte apart from the second comparison:
// 0x00600137 tests C3 and C0 with `test ah,0x41` where 0x00600067 tests C0 and
// C2 with `test ah,0x5`, and the jump is `jne` rather than `jp`.  That turns
// the search from smallest into largest -- the seed is replaced when the
// candidate is strictly above it rather than strictly below.
//
// The guard against zero, the seed, the re-read of the count and the walk are
// the same in both, so what is written here is written the same way.
float NFS_THISCALL LargestPositiveOverLaps_6000a0(void* self, unsigned column) {
    float best = At<float>(self, 0x19bcu + column * 4u);

    int row = 1;
    unsigned char* candidate =
        static_cast<unsigned char*>(self) + 0x19fcu + column * 4u;

    for (;;) {
        if (row >= RowCount(At<void*>(self, 0x1968u))) { break; }

        const float value = *reinterpret_cast<const float*>(candidate);
        if (value > 0.0f && value > best) { best = value; }

        ++row;
        candidate += 0x40u;
    }

    return best;
}

// 0x006004D0, thiscall, no stack arguments, bare `ret`.
//
// A lerp from the object's own +0x18 towards a hundred, by a fraction clamped
// into [0, 1].  The fraction is what 0x005FCD80 answers for the race object at
// +0x1968 of the world at 0x0091E000 -- that reader's key is 0xE0D01505, and
// its body ends on `fld DWORD PTR [eax]`, so the fraction arrives as a float.
//
// The two clamps are written apart on purpose, because the original decides
// them on two different values.  `fst DWORD PTR [esp+0x4]` at 0x006004E4 puts
// the rounded fraction in a slot and leaves the unrounded one on the register
// stack, and it is the unrounded one that `fcomp` at 0x006004E8 tests against
// zero, while every later use reads the slot back.  Here the reader answers a
// float already, so the two are the same number and the split costs nothing --
// but writing it as one value would be writing a different function.
//
// The lower clamp is `test ah,0x41` with `jne`, a plain jump on ZF, so it
// keeps the fraction only on a strict "greater" and a NaN takes the zero.  The
// upper one compares the other way round -- one against the fraction -- and is
// `test ah,0x5` with `jp`, which sends "greater", "equal" and "unordered" to
// the same branch; that is `!(1.0f < fraction)`, and a NaN keeps the fraction
// rather than taking the cap.  The two are not each other's mirror and are not
// written as if they were.
//
// The answer is left as it comes off `faddp` at 0x00600526, eighty bits wide,
// because the original rounds nothing before its `ret`.
long double NFS_THISCALL GRacerInfo_GetHudPctRaceComplete(void* self) {
    auto* const racer_info = static_cast<::nfs::race::GRacerInfo*>(self);
    void* const race = At<void*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968u);
    const float fraction = static_cast<float>(reinterpret_cast<const ::nfs::race::RaceParameters*>(race)->Read<float>(0xe0d01505u));

    float clamped;
    if (!(fraction > 0.0f)) {
        clamped = 0.0f;
    } else {
        clamped = !(1.0f < fraction) ? fraction : 1.0f;
    }

    const long double toward =
        (1.0f - static_cast<long double>(clamped)) * racer_info->distancePercent;
    return toward + static_cast<long double>(clamped) * 100.0f;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005fffd0, nfs::attrib::SmallestPositiveOverLaps_5fffd0);
NFS_DIAGNOSTIC_CODE(0x005fffd0, nfs::attrib::SmallestPositiveOverLaps_5fffd0);
NFS_BIND_CODE(0x006000a0, nfs::attrib::LargestPositiveOverLaps_6000a0);
NFS_DIAGNOSTIC_CODE(0x006000a0, nfs::attrib::LargestPositiveOverLaps_6000a0);
NFS_BIND_CODE(0x006004d0, nfs::attrib::GRacerInfo_GetHudPctRaceComplete);
NFS_DIAGNOSTIC_CODE(0x006004d0, nfs::attrib::GRacerInfo_GetHudPctRaceComplete);
