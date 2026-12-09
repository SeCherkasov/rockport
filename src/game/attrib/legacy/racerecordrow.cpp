#include "game/race/status/race_publication.h"
#include "game/race/parameters/packed_race_number.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/database/race_database.h"
#include "game/race/racers/racer_info.h"
#include "game/race/status/race_status.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
float NFS_THISCALL SmallestPositiveOverLaps_5fffd0(void* self, unsigned column);
long double NFS_THISCALL Time_565f20(void* self);
}  // namespace nfs::attrib
namespace nfs::frontend {
}  // namespace nfs::frontend



// 0x00602320, 576 bytes, thiscall, `ret 0x4` -- `this` in ecx (`mov esi,ecx`
// at 0x00602331) and one stack word, read as a byte at 0x0060250F from
// [esp+0x24], which is [esp_entry+4] after `sub esp,0x10` and four pushes.
// One caller: 0x006119F0.
//
// The body keeps one row of a small table up to date for the race that is
// running now. Its four moving parts, in the order it does them:
//
// 1. The row. `this` holds a count at +0x00 and the rows at +0x3C, 0x10 bytes
//    apart. The walk at 0x00602365 stops on the first empty row and on the
//    first row whose tag already matches; the tag is what 0x005FAB40 answers
//    for the race description at *0x0091E000 +0x1968. An empty row is claimed
//    at 0x00602377. Note that the walk falls out of its own bottom into the
//    same claim: when every row is taken and none matches, the write lands one
//    row past the last. That is what the original does and it is written out
//    here rather than guarded, because a guard would change which row gets
//    written on a full table.
//
// 2. The two halfword counters at row+0xC and row+0xE. Both are held in ticks
//    of whatever 0x00527D40 answers -- a cached rate, computed once and kept
//    at 0x0091CCA8 -- and both are rebuilt the same way: divide the stored
//    count by the rate to get seconds, take the larger of that and a candidate,
//    and multiply by the rate again. The rate is asked for afresh at every one
//    of the four points the original asks.
//
//    The two are not written alike, and the difference is in the disassembly
//    rather than in the shape. On the +0xC side the quotient stays on the
//    register stack for its comparison (`fcomp st(1)` at 0x006023A8) and is
//    only narrowed when it wins (`fstp DWORD PTR [esp+0x10]` at 0x006023BD).
//    On the +0xE side it is narrowed first (`fstp DWORD PTR [esp+0x10]` at
//    0x006023FE) and the comparison at 0x00602407 is against the narrowed
//    word. Each `fst`/`fstp` of the original is a rounding slot here.
//
//    Both comparisons are `test ah,0x41` + `jne`, which jumps unless C3 and C0
//    are both clear, and both clear is "greater" alone. So each is a plain
//    `candidate > quotient` in C++, false on a NaN -- and on a NaN the
//    original keeps the quotient, which is what the jump does.
//
// 3. The tracked value at row+0x8, chosen by the race type. 0x005FAA20 is
//    nfs::frontend::RaceTypeId_5faa20 and answers 0..10; 0x00602443 refuses
//    anything above ten, and the byte table at 0x00602578 sends the eleven ids
//    through the five bodies of the jump table at 0x00602560:
//
//      ids 0, 2, 4, 9, 10 -> 0x00602491   the elapsed time of 0x00565F20, kept
//                                         if it is the smaller
//      ids 1, 3           -> 0x0060245A   the lap column of 0x005FFFD0, kept
//                                         if it is the smaller
//      id  5              -> 0x006024B4   the float at +0x120, kept if larger
//      id  6             -> 0x006024D5   the same float truncated to an int,
//                                         kept if larger -- and compared
//                                         UNSIGNED (`jbe` at 0x006024E9)
//      id  7              -> 0x006024F0   the same body as id 5, emitted twice
//      id  8              -> nothing
//
//    Every one of the five opens with `test BYTE PTR [row+0x4],0x3`: with
//    neither bit set the row has nothing in it yet and the value goes in
//    unconditionally, no comparison made. The two "smaller" bodies use
//    `test ah,0x5` + `jp`, where only "less" has odd parity, so the store
//    happens on `value < stored` alone and an unordered pair keeps what is
//    there. The two "larger" bodies use `test ah,0x41` + `jne`, so the store
//    happens on `value > stored` alone.
//
//    The two "smaller" bodies call their reader twice -- once for the
//    comparison at 0x00602460/0x00602497 and again for the store at
//    0x0060247D/0x006024A8 -- and that is kept: both readers walk live state.
//
//    Row+0x8 is written as a float in the first two bodies (`fstp DWORD PTR`)
//    and as a plain word in the last three (`mov`), and read back as a float
//    in three and as an unsigned in one. Four bytes at one address under two
//    types is what `make types` is for, so every non-float write goes through
//    ::nfs::StoreWord and every read that crosses the type goes through the
//    same memcpy.
//
// 4. The stamp. Only when the caller's byte says so: the row is marked with
//    bit 2 when *0x0091E000 +0x1964 is exactly 2 and with bit 1 otherwise
//    (0x00602528), and then 0x006022A0 is run over `this`.
//
// The body carries no exception frame of its own -- it opens on a plain
// `sub esp,0x10`.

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

// Row+0x8 under the type the instruction at hand uses, without letting the
// compiler decide the two cannot be the same four bytes.
template <class T>
T LoadWord(const void* base, unsigned offset) {
    static_assert(sizeof(T) == 4, "the row holds this field a word at a time");
    T value;
    __builtin_memcpy(&value,
                     static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

// 0x005FAB40 -- the tag of the race description. Thiscall, nothing on the
// stack, bare `ret` at both exits, ecx read before anything is written. Not
// ours.

// 0x005EB4E0 -- the object the tracked values are read out of. Thiscall on
// *0x0091E000, nothing on the stack, bare `ret`. Not ours.

// 0x00527D40 -- the cached rate. Cdecl, no arguments, bare `ret`; the answer
// is computed once and kept at 0x0091CCA8. Not ours.
using RateFn = unsigned ();

// 0x005E3390 -- the candidate for row+0xE. Thiscall, nothing on the stack,
// bare `ret`. Both of its exits leave the answer on the register stack after
// arithmetic (`fdivr` at 0x005E33C3) or as an exact zero, so it is taken here
// at full width. Not ours.
using ProgressFn = long double NFS_THISCALL(void* current);

// 0x00565F20 -- the elapsed time. Thiscall, nothing on the stack, bare `ret`;
// it hands its object on at +0x14C to 0x005DDEC0, which ends on `fadd` at
// 0x005DDED1. Wide for the same reason. Not ours.
using ElapsedFn = long double NFS_THISCALL(void* current);

// 0x005FFFD0 -- nfs::attrib::SmallestPositiveOverLaps_5fffd0. Thiscall, one
// stack word, `ret 0x4`; it ends on `fld DWORD PTR [esp+0x14]`, so the answer
// is a narrow float. Ours, hence CodeAt.
using LapColumnFn = float NFS_THISCALL(void* owner, unsigned column);

// 0x005FAA20 -- nfs::frontend::RaceTypeId_5faa20. Thiscall, nothing on the
// stack, bare `ret`, and the answer is signed. Ours, hence CodeAt.

// 0x006022A0 -- the sweep over `this` that closes the body. Thiscall, nothing
// on the stack, bare `ret`. Not ours.
using SweepFn = void NFS_THISCALL(void* self);

constexpr auto kOwner = [] { return ::nfs::race::PublishedRaceStatus::Address(); };
constexpr unsigned kRowSize = 0x10u;

inline int Rate() { return ::nfs::race::PackedRaceNumber::RatioScale(); }

// The counter rebuild both halves share, up to where they differ. The stored
// halfword is read zero-extended (`movzx` at 0x00602379 and 0x006023DB) and
// the rate is signed (`fild` of the whole word).
inline float StoredSeconds(unsigned stored) {
    volatile float widened = static_cast<float>(static_cast<int>(stored));
    const float seconds = widened;
    return seconds;
}

inline unsigned short InTicks(float seconds) {
    return static_cast<unsigned short>(
        static_cast<int>(static_cast<long double>(Rate()) * seconds));
}

}  // namespace

void NFS_THISCALL RefreshRaceRow_602320(void* self, unsigned char stamp) {
    void* const owner = Global<void*>(NFS_LOCATION_ADDRESS(kOwner));
    void* const description = At<void*>(owner, 0x1968);
    const unsigned tag = static_cast<unsigned>(reinterpret_cast<const ::nfs::race::RaceParameters*>(description)->EventHash());

    void* const current =
        ::nfs::race::RaceStatus::FindWinningPlayerInfo(
            static_cast<::nfs::race::RaceStatus*>(Global<void*>(NFS_LOCATION_ADDRESS(kOwner))));
    if (current == nullptr) {
        return;
    }

    // The row, found or claimed. The walk is the original's, bottom fall-out
    // included: `cmp ecx,edx; jb` at 0x00602373 leaves the cursor one row past
    // the last when nothing matched.
    const unsigned rows = At<unsigned>(self, 0x00);
    unsigned char* row = At<unsigned char*>(self, 0x3c);
    bool matched = false;
    if (rows != 0) {
        unsigned index = 0;
        for (;;) {
            const unsigned held = *reinterpret_cast<unsigned*>(row);
            if (held == 0) {
                break;
            }
            if (held == tag) {
                matched = true;
                break;
            }
            row += kRowSize;
            ++index;
            if (index >= rows) {
                break;
            }
        }
    }
    if (!matched) {
        *reinterpret_cast<unsigned*>(row) = tag;
    }

    // row+0xC: the quotient is compared wide and narrowed only if it wins.
    {
        const unsigned stored = At<unsigned short>(row, 0x0c);
        const float seconds = StoredSeconds(stored);
        const long double quotient =
            static_cast<long double>(seconds) /
            static_cast<long double>(Rate());
        const float candidate = At<float>(current, 0x100);
        float chosen;
        if (candidate > quotient) {
            chosen = candidate;
        } else {
            volatile float narrowed = static_cast<float>(quotient);
            chosen = narrowed;
        }
        At<unsigned short>(row, 0x0c) = InTicks(chosen);
    }

    // row+0xE: the quotient is narrowed first and the comparison is against
    // the narrowed word.
    {
        const unsigned stored = At<unsigned short>(row, 0x0e);
        const float seconds = StoredSeconds(stored);
        volatile float narrowed =
            static_cast<float>(static_cast<long double>(seconds) /
                               static_cast<long double>(Rate()));
        const float quotient = narrowed;
        const long double candidate =
            static_cast<const ::nfs::race::RacerInfo*>(current)->AverageSpeed();
        float chosen;
        if (candidate > quotient) {
            volatile float settled = static_cast<float>(candidate);
            chosen = settled;
        } else {
            chosen = quotient;
        }
        At<unsigned short>(row, 0x0e) = InTicks(chosen);
    }

    const bool seeded = (At<unsigned char>(row, 0x04) & 0x3u) != 0;
    const int race_type =
        static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(description)->RaceType());

    switch (race_type) {
        case 0:
        case 2:
        case 4:
        case 9:
        case 10: {
            bool store = true;
            if (seeded) {
                const long double value =
                    ::nfs::Named<ElapsedFn>(&::nfs::attrib::Time_565f20)(current);
                store = value < LoadWord<float>(row, 0x08);
            }
            if (store) {
                const long double value =
                    ::nfs::Named<ElapsedFn>(&::nfs::attrib::Time_565f20)(current);
                ::nfs::StoreWord(row, 0x08, static_cast<float>(value));
            }
            break;
        }
        case 1:
        case 3: {
            bool store = true;
            if (seeded) {
                const float value = ::nfs::Named<LapColumnFn>(&::nfs::attrib::SmallestPositiveOverLaps_5fffd0)(
                    Global<void*>(NFS_LOCATION_ADDRESS(kOwner)), At<unsigned>(current, 0x0c));
                store = value < LoadWord<float>(row, 0x08);
            }
            if (store) {
                const float value = ::nfs::Named<LapColumnFn>(&::nfs::attrib::SmallestPositiveOverLaps_5fffd0)(
                    Global<void*>(NFS_LOCATION_ADDRESS(kOwner)), At<unsigned>(current, 0x0c));
                ::nfs::StoreWord(row, 0x08, value);
            }
            break;
        }
        case 5:
        case 7: {
            bool store = true;
            if (seeded) {
                store = At<float>(current, 0x120) > LoadWord<float>(row, 0x08);
            }
            if (store) {
                ::nfs::StoreWord(row, 0x08, At<unsigned>(current, 0x120));
            }
            break;
        }
        case 6: {
            const int value = static_cast<int>(At<float>(current, 0x120));
            bool store = true;
            if (seeded) {
                store = static_cast<unsigned>(value) >
                        LoadWord<unsigned>(row, 0x08);
            }
            if (store) {
                ::nfs::StoreWord(row, 0x08, value);
            }
            break;
        }
        default:
            break;
    }

    if (stamp == 0) {
        return;
    }

    if (At<int>(Global<void*>(NFS_LOCATION_ADDRESS(kOwner)), 0x1964) == 2) {
        At<unsigned>(row, 0x04) |= 2u;
    } else {
        At<unsigned>(row, 0x04) |= 1u;
    }
    reinterpret_cast<::nfs::race::RaceDatabase*>(self)->RefreshBins();
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00602320, nfs::attrib::RefreshRaceRow_602320);
NFS_DIAGNOSTIC_CODE(0x00602320, nfs::attrib::RefreshRaceRow_602320);
