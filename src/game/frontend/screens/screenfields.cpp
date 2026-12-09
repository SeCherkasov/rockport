#include "game/race/status/race_publication.h"
#include "game/frontend/legacy/eastereggs.h"
#include "game/frontend/flow/availability_override.h"
#include "game/frontend/career/unlock_records.h"
#include "core/hash.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/field.h"
#include "game/string/string.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>
#include <cstdint>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::frontend {
void ElementExtent_515520(void* element, float* across, float* down);
void ElementOrigin_514fd0(void* element, float* across, float* down);
}  // namespace nfs::frontend

// The band between 0x00575550 and 0x00577680, taken as one file because the
// bodies in it share three pieces of state and nothing else does.
//
// Career unlock records are shared with the profile serializer. The separate
// byte table supplies the default comparison values for those same slots.

// The second is the flag byte at 0x00926124 with the object at 0x0091E004:
// six bodies fold the flag into an answer and then ask 0x005DCA70 about a key.
// That one is ours, so it is called by name; an OriginalAt on an address we
// have replaced would come straight back here. The same goes for HashString
// (0x004519D0), CopyN (0x00460CA0), Compare (0x00460D20), CompareNoCase
// (0x00460DD0), SelectEntryByKey (0x00514D10), SelectByName (0x00524850),
// ReadBiasedCounters (0x00515960).
//
// Live marker transactions and snapshots belong to map/marker_record_bank.cpp.
//
// Two addresses the originals call are five-byte relays that are ours now --
// 0x00652AD0 onto 0x007C66D0 and 0x00652B10 onto 0x007C7250. A relay of ours
// answers to a convention with nothing on the stack, so calling it by name
// would drop the argument the original pushes; the far end is used one hop
// early instead, as the relays' other callers across the tree do.

namespace nfs::math {
// math/scalar.cpp, the instantiation registered on 0x00515960.
template <unsigned FirstCounter, unsigned FirstBias, unsigned SecondCounter,
          unsigned SecondBias>
void ReadBiasedCounters(float* first, float* second);
}  // namespace nfs::math

namespace nfs::frontend {
// frontend/taillink.cpp
// frontend/nodewalk.cpp
void* SelectByName(const char* name, const void* key);
void SelectEntryByKey(void* self, const void* key, char alsoClear);
// frontend/recordat.cpp
bool NFS_THISCALL TestOrClaim_5dca70(void* self, unsigned key, unsigned mask);
}  // namespace nfs::frontend

namespace nfs::frontend {
constinit CareerUnlockRows careerUnlockRows{};

namespace {

using DefaultLimits = unsigned char[kCareerUnlockCount];
alignas(4) constinit DefaultLimits defaultLimits{};

DefaultLimits& UnlockDefaultLimits() {
    return defaultLimits;
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// `rep stosd`. The answer is where edi stopped, because 0x00576340 writes one
// trailing byte at that very place.
void* FillDwords(void* destination, unsigned value, unsigned count) {
    __asm__ volatile("rep stosl"
                     : "+D"(destination), "+c"(count)
                     : "a"(value)
                     : "memory");
    return destination;
}

// The object every one of the checks below starts from: a global pointer, and
// the field at +0x10 of what it points at.
void* Owner() { return At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10); }

// The body 0x00576560 and 0x005765F0 share byte for byte. Both are called
// through 0x00576700 with the same two arguments in the same two slots and a
// different number of ignored ones after them, which is the only difference
// between the two entry points.
unsigned char BelowRowLimit(int index, int value) {
    void* const owner = Owner();
    const int limit = static_cast<signed char>(UnlockRows()[index].bytes[4]);
    unsigned char answer = (value <= limit) ? 1u : 0u;
    answer |= static_cast<unsigned char>((At<unsigned>(owner, 0xac) >> 14) & 1u);
    answer |= At<unsigned char>(owner, 0x90dc);
    answer |= ::nfs::frontend::ContentAvailabilityOverride::Byte();
    return answer;
}

}  // namespace

// 0x00575AA0. The first wide character that is a newline or a caret, and null
// when there is none. The original keeps walking one unit past the hit before
// its `test eax,eax` at the top of the loop lets it out; the extra read is of
// a unit inside the string and nothing is done with it.
short* NFS_STDCALL FindBreak_575aa0(short* text) {
    short* found = nullptr;
    unsigned short unit = static_cast<unsigned short>(*text);
    if (unit == 0u) {
        return found;
    }
    while (found == nullptr) {
        if (unit == 0x0au || unit == 0x5eu) {
            found = text;
        }
        unit = static_cast<unsigned short>(text[1]);
        ++text;
        if (unit == 0u) {
            break;
        }
    }
    return found;
}

// 0x00575AE0. The terminator of a wide string.
short* NFS_STDCALL EndOf_575ae0(short* text) {
    while (*text != 0) {
        ++text;
    }
    return text;
}


// 0x00576340. Both arrays emptied and sixteen bytes of the second one set to
// their starting values. The second array is fourteen dwords and one byte --
// the original's `rep stosd` is followed by a single `stosb`.
void DefaultUnlockData() {
    FillDwords(UnlockRows(), 0u, sizeof(CareerUnlockRows) / sizeof(unsigned));

    auto& limits = UnlockDefaultLimits();
    void* const tail = FillDwords(limits, 0u, sizeof(limits) / sizeof(unsigned));
    *static_cast<unsigned char*>(tail) = 0u;

    limits[4] = 3u;
    limits[5] = 4u;
    limits[6] = 3u;
    limits[7] = 4u;
    limits[8] = 4u;
    limits[9] = 3u;
    limits[10] = 3u;
    limits[11] = 4u;
    limits[12] = 5u;
    limits[13] = 6u;
    limits[14] = 6u;
    limits[15] = 6u;
    limits[17] = 4u;
    limits[18] = 4u;
    limits[23] = 3u;
    limits[40] = 6u;
}

// 0x005763C0. A value clamped at zero from below and written into a row as a
// byte. The `&1` arm writes the second pair only; the `&2` arm writes both
// pairs, and neither bit set writes nothing.
void Store_5763c0(unsigned index, unsigned char which, int value) {
    if (value < 0) {
        value = 0;
    }
    auto& row = UnlockRows()[index].bytes;
    const unsigned char byte = static_cast<unsigned char>(value);
    if ((which & 1u) != 0u) {
        row[4] = byte;
        row[5] = byte;
        return;
    }
    if ((which & 2u) != 0u) {
        row[0] = byte;
        row[1] = byte;
        row[4] = byte;
        row[5] = byte;
    }
}

// 0x00576410. A counter in the row stepped on and wrapped past three, and the
// value beside it filled with 0xFF when it wraps. The comparison is signed --
// the original uses `jle` on a byte register.
void Bump_576410(unsigned index, unsigned char which) {
    auto& row = UnlockRows()[index].bytes;
    if ((which & 1u) != 0u) {
        const signed char stepped = static_cast<signed char>(row[6] + 1);
        row[6] = static_cast<unsigned char>(stepped);
        if (stepped > 3) {
            row[6] = 0u;
            row[5] = 0xffu;
        }
        return;
    }
    if ((which & 2u) != 0u) {
        const signed char stepped = static_cast<signed char>(row[2] + 1);
        row[2] = static_cast<unsigned char>(stepped);
        if (stepped > 3) {
            row[2] = 0u;
            row[1] = 0xffu;
        }
    }
}

// 0x00576470. Three fixed groups of rows, one per code, asked whether any of
// them holds something other than 0xFF. The rows are named one by one because
// that is how the original names them: an absolute address per comparison,
// with no index anywhere in the body.
unsigned char AnySet_576470(unsigned code) {
    if (code == 1u) {
        unsigned char answer =
            static_cast<unsigned char>(UnlockRows()[15].bytes[1] != 0xffu);
        answer |= static_cast<unsigned char>(UnlockRows()[14].bytes[1] != 0xffu);
        answer |= static_cast<unsigned char>(UnlockRows()[13].bytes[1] != 0xffu);
        answer |= static_cast<unsigned char>(UnlockRows()[12].bytes[1] != 0xffu);
        answer |= static_cast<unsigned char>(UnlockRows()[11].bytes[1] != 0xffu);
        return answer;
    }
    if (code == 2u) {
        unsigned char answer =
            static_cast<unsigned char>(UnlockRows()[10].bytes[1] != 0xffu);
        answer |= static_cast<unsigned char>(UnlockRows()[9].bytes[1] != 0xffu);
        answer |= static_cast<unsigned char>(UnlockRows()[8].bytes[1] != 0xffu);
        answer |= static_cast<unsigned char>(UnlockRows()[7].bytes[1] != 0xffu);
        answer |= static_cast<unsigned char>(UnlockRows()[6].bytes[1] != 0xffu);
        answer |= static_cast<unsigned char>(UnlockRows()[5].bytes[1] != 0xffu);
        answer |= static_cast<unsigned char>(UnlockRows()[4].bytes[1] != 0xffu);
        return answer;
    }
    if (code == 3u) {
        unsigned char answer =
            static_cast<unsigned char>(UnlockRows()[40].bytes[1] != 0xffu);
        answer |= static_cast<unsigned char>(UnlockRows()[18].bytes[1] != 0xffu);
        answer |= static_cast<unsigned char>(UnlockRows()[23].bytes[1] != 0xffu);
        answer |= static_cast<unsigned char>(UnlockRows()[43].bytes[1] != 0xffu);
        answer |= static_cast<unsigned char>(UnlockRows()[17].bytes[1] != 0xffu);
        answer |= static_cast<unsigned char>(UnlockRows()[50].bytes[1] != 0xffu);
        return answer;
    }
    return 0u;
}

// 0x00576560 and 0x005765F0, the same body under two addresses. Five stack
// slots at the first, four at the second, and only the second and the third
// are read at either; the arity is the caller's, not the body's.
unsigned char Check_576560(unsigned, int index, int value, unsigned, unsigned) {
    return BelowRowLimit(index, value);
}

unsigned char Check_5765f0(unsigned, int index, int value, unsigned) {
    return BelowRowLimit(index, value);
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using HashStringFn = decltype(::nfs::HashString);

// 0x005765A0. The key is asked about with mask 4, and the flag byte is folded
// in; a key equal to the hash of "19.8.31" answers yes on its own. The flag is
// read before the call and the hash is taken after it, which is the order the
// original runs them in.
unsigned char Check_5765a0(unsigned, unsigned key, unsigned) {
    unsigned char answer = ::nfs::frontend::ContentAvailabilityOverride::Byte();
    answer |= static_cast<unsigned char>(::nfs::frontend::TestOrClaim_5dca70(
        Global<void*>(::nfs::race::PublishedRaceDatabase::Address()), key, 4u));
    if (key == ::nfs::Named<HashStringFn>(&::nfs::HashString)(reinterpret_cast<const char*>(
        NFS_AT(rdata_008A0498)))) {
        return 1u;
    }
    return answer;
}

// 0x00576630. The same key asked about twice, under mask 4 and mask 0x10, with
// the global re-read between the two calls the way the original re-reads it.
unsigned char Check_576630(unsigned, unsigned key) {
    unsigned char answer = ::nfs::frontend::ContentAvailabilityOverride::Byte();
    answer |= static_cast<unsigned char>(::nfs::frontend::TestOrClaim_5dca70(
        Global<void*>(::nfs::race::PublishedRaceDatabase::Address()), key, 4u));
    answer |= static_cast<unsigned char>(::nfs::frontend::TestOrClaim_5dca70(
        Global<void*>(::nfs::race::PublishedRaceDatabase::Address()), key, 0x10u));
    return answer;
}

// 0x00576670. The first byte of the row rather than the fifth, and a fourth
// argument that adds two more ways to answer yes: the limit stepped by one,
// and -- when the row's byte still matches the parallel array at 0x0091CCC0 --
// a fixed limit of seven.
unsigned char Check_576670(unsigned, int index, int value,
                           unsigned char extra) {
    void* const owner = Owner();
    const unsigned char raw = UnlockRows()[index].bytes[0];
    const int limit = static_cast<signed char>(raw);

    unsigned char answer =
        static_cast<unsigned char>((At<unsigned>(owner, 0xac) >> 14) & 1u);
    answer |= (value <= limit) ? 1u : 0u;
    answer |= At<unsigned char>(owner, 0x90dc);
    answer |= ::nfs::frontend::ContentAvailabilityOverride::Byte();

    if (extra != 0) {
        answer |= (value <= limit + 1) ? 1u : 0u;
        if (raw == UnlockDefaultLimits()[index]) {
            answer |= (value <= 7) ? 1u : 0u;
        }
    }
    return answer;
}

// 0x005766E0. The key under mask 8, with the flag byte folded in.
unsigned char Check_5766e0(unsigned, unsigned key) {
    unsigned char answer = ::nfs::frontend::ContentAvailabilityOverride::Byte();
    answer |= static_cast<unsigned char>(::nfs::frontend::TestOrClaim_5dca70(
        Global<void*>(::nfs::race::PublishedRaceDatabase::Address()), key, 8u));
    return answer;
}

// 0x00576700. The three row checks above under one mask. The flag byte short
// circuits the whole thing, and the first arm assigns where the other two OR:
// the slot it writes into has just been zeroed.
//
// The three calls do not agree on how many arguments they take. The first gets
// all five, the other two get four -- the fifth of this one in the fourth
// slot -- and that is the shape the original pushes.
unsigned char Any_576700(unsigned mask, int index, int value, unsigned fourth,
                         unsigned char extra) {
    if (::nfs::frontend::ContentAvailabilityOverride::Byte() != 0) {
        return 1u;
    }
    unsigned char answer = 0u;
    if ((mask & 1u) != 0u) {
        answer = Check_576560(mask, index, value, fourth, extra);
    }
    if ((mask & 2u) != 0u) {
        answer |= Check_576670(mask, index, value, extra);
    }
    if ((mask & 4u) != 0u) {
        answer |= Check_5765f0(mask, index, value, extra);
    }
    return answer;
}

// 0x00576790. The key checks under one mask, with the middle arm written out
// here rather than called: the original asks 0x005DCA70 about mask 8 in place
// and folds the flag byte in beside it.
unsigned char Any_576790(unsigned mask, unsigned key, unsigned third) {
    if (::nfs::frontend::ContentAvailabilityOverride::Byte() != 0) {
        return 1u;
    }
    unsigned char answer = 0u;
    if ((mask & 1u) != 0u) {
        answer = Check_5765a0(mask, key, third);
    }
    if ((mask & 2u) != 0u) {
        const unsigned char flag = ::nfs::frontend::ContentAvailabilityOverride::Byte();
        answer |= static_cast<unsigned char>(
            static_cast<unsigned char>(::nfs::frontend::TestOrClaim_5dca70(
                Global<void*>(::nfs::race::PublishedRaceDatabase::Address()), key, 8u)) |
            flag);
    }
    if ((mask & 4u) != 0u) {
        answer |= Check_576630(mask, key);
    }
    return answer;
}

// 0x00576800. A row field against an expected value. The sentinel -2 asks a
// different question -- is the field set at all -- and only for the two bits
// that name a field; a mask with neither bit falls through to the same last
// arm the ordinary path ends in.
int Match_576800(unsigned char which, unsigned index, int expected) {
    const auto& row = UnlockRows()[index].bytes;
    if (expected == -2) {
        if ((which & 1u) != 0u) {
            return (row[5] != 0xffu) ? 1 : 0;
        }
        if ((which & 2u) != 0u) {
            return (row[1] != 0xffu) ? 1 : 0;
        }
    } else if ((which & 2u) != 0u) {
        return (static_cast<signed char>(row[1]) == expected) ? 1 : 0;
    }
    return (static_cast<signed char>(row[5]) == expected) ? 1 : 0;
}

// 0x00576870. The named fields of a row put back to 0xFF.
void Clear_576870(unsigned index, unsigned char which) {
    auto& row = UnlockRows()[index].bytes;
    if ((which & 1u) != 0u) {
        row[5] = 0xffu;
    }
    if ((which & 2u) != 0u) {
        row[1] = 0xffu;
    }
}

// 0x00576A20. Six version strings hashed one after another and compared with
// the key. The first says no outright; the next four defer to the byte at
// 0x008F8718; the last defers to a lookup on the object at 0x008F8408 and then
// to bit 13 of the word at +0xAC. Everything else says yes.
//
// The lookup goes to 0x00653050 rather than to the 0x006530A0 the original
// calls: that wrapper is ours, and it does no more than push the constant zero
// beside the argument, so the far end is used one hop early with the zero
// written out.
unsigned char Allowed_576a20(unsigned key) {
    if (key == ::nfs::Named<HashStringFn>(&::nfs::HashString)(reinterpret_cast<const char*>(
        NFS_AT(rdata_008A0C60)))) {
        return 0u;
    }
    if (key == ::nfs::Named<HashStringFn>(&::nfs::HashString)(reinterpret_cast<const char*>(
        NFS_AT(rdata_008A0C58))) ||
        key == ::nfs::Named<HashStringFn>(&::nfs::HashString)(reinterpret_cast<const char*>(
            NFS_AT(rdata_008A0C50))) ||
        key == ::nfs::Named<HashStringFn>(&::nfs::HashString)(reinterpret_cast<const char*>(
            NFS_AT(rdata_008A0C48))) ||
        key == ::nfs::Named<HashStringFn>(&::nfs::HashString)(reinterpret_cast<const char*>(
            NFS_AT(rdata_008A0C40)))) {
        return static_cast<unsigned char>(
            Global<unsigned char>(NFS_AT(data_008F8718)) != 0);
    }
    if (key == ::nfs::Named<HashStringFn>(&::nfs::HashString)(reinterpret_cast<const char*>(
        NFS_AT(rdata_008A0498)))) {
        using LookupFn = unsigned char NFS_THISCALL(void*, unsigned, unsigned);
        if (::nfs::CodeAt<LookupFn>(0x00653050u)(
                CurrentEasterEggs(), 3u, 0u) == 0) {
            return 0u;
        }
        if (((At<unsigned>(Owner(), 0xac) >> 13) & 1u) != 0u) {
            return 0u;
        }
    }
    return 1u;
}

// 0x00576AD0. Ten keys, spelled in the original as a binary search over their
// unsigned order. Which of them matched is not asked; only whether one did.
unsigned char Known_576ad0(unsigned key) {
    switch (key) {
        case 0x02d642b8u:
        case 0x03d3401au:
        case 0x03d8a6d1u:
        case 0x363a1feau:
        case 0x54653c71u:
        case 0x54655133u:
        case 0x582f21d9u:
        case 0x634d1bd2u:
        case 0xe1075862u:
        case 0xe115ead0u:
            return 1u;
        default:
            return 0u;
    }
}

// 0x00576B30. Three keys in a row defer to the byte at 0x008F8718; everything
// outside the range says yes.
unsigned char Allowed_576b30(unsigned key) {
    if (key < 0x0013d0c8u || key > 0x0013d0cau) {
        return 1u;
    }
    return static_cast<unsigned char>(Global<unsigned char>(NFS_AT(data_008F8718)) != 0);
}

namespace {

struct MarkerKindRecord {
    const char* name;
    const char* alternate;
    std::uint32_t kind;
};
static_assert(sizeof(MarkerKindRecord) == 0xc);
static_assert(offsetof(MarkerKindRecord, alternate) == 0x4);
static_assert(offsetof(MarkerKindRecord, kind) == 0x8);
constexpr unsigned kMarkerKindCount = 21;

extern const char kBackroom[] __asm__("rdata_008A0D48");
extern const char kBrakes[] __asm__("rdata_008A0D40");
extern const char kChassis[] __asm__("rdata_008A0D38");
extern const char kEngine[] __asm__("rdata_008A0D30");
extern const char kInduction[] __asm__("rdata_008A0D24");
extern const char kNos[] __asm__("rdata_008A0D20");
extern const char kTires[] __asm__("rdata_008A0D18");
extern const char kTransmission[] __asm__("rdata_008A0D08");
extern const char kBodykit[] __asm__("rdata_008A0D00");
extern const char kDecals[] __asm__("rdata_008A0CF8");
extern const char kHood[] __asm__("rdata_008A0CF0");
extern const char kPaint[] __asm__("rdata_008A0CE4");
extern const char kRims[] __asm__("rdata_008A0CDC");
extern const char kRoofscoop[] __asm__("rdata_008A0CD0");
extern const char kSpoiler[] __asm__("rdata_008A0CC8");
extern const char kVinyls[] __asm__("rdata_008A0CC0");
extern const char kAddImpoundBox[] __asm__("rdata_008A0CB0");
extern const char kCashBonus[] __asm__("rdata_008A0CA4");
extern const char kOutOfJailFree[] __asm__("rdata_008A0C90");
extern const char kPinkSlip[] __asm__("rdata_008A0C84");
extern const char kReleaseCarFromImpound[] __asm__("rdata_008A0C68");

constinit MarkerKindRecord markerKindCatalog[kMarkerKindCount] = {
    {kBackroom, kBrakes, 1u},
    {kBackroom, kChassis, 5u},
    {kBackroom, kEngine, 2u},
    {kBackroom, kInduction, 4u},
    {kBackroom, kNos, 3u},
    {kBackroom, kTires, 6u},
    {kBackroom, kTransmission, 7u},
    {kBackroom, kBodykit, 8u},
    {kBackroom, kDecals, 15u},
    {kBackroom, kHood, 9u},
    {kBackroom, kPaint + 8, 13u},
    {kBackroom, kPaint, 16u},
    {kBackroom, kRims, 11u},
    {kBackroom, kRoofscoop, 12u},
    {kBackroom, kSpoiler, 10u},
    {kBackroom, kVinyls, 14u},
    {kAddImpoundBox, nullptr, 20u},
    {kCashBonus, nullptr, 19u},
    {kOutOfJailFree, nullptr, 17u},
    {kPinkSlip, nullptr, 18u},
    {kReleaseCarFromImpound, nullptr, 21u},
};

const volatile MarkerKindRecord* MarkerKindRecords() {
    return markerKindCatalog;
}

struct PartSlotRecord {
    const char* name;
    std::uint32_t slot;
};
static_assert(sizeof(PartSlotRecord) == 8);
static_assert(offsetof(PartSlotRecord, slot) == 4);
constexpr unsigned kPartSlotCount = 18;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
constexpr PartSlotRecord partSlotCatalog[] = {
    {"brakes", 0x05u},
    {"chassis", 0x06u},
    {"engine", 0x08u},
    {"induction", 0x09u},
    {"nos", 0x0au},
    {"tires", 0x04u},
    {"transmission", 0x07u},
    {"bodykit", 0x0bu},
    {"decals", 0x32u},
    {"hood", 0x0eu},
    {"hud", 0x11u},
    {"numbers", 0x2bu},
    {"paint", 0x17u},
    {"rims", 0x0du},
    {"roofscoop", 0x0fu},
    {"spoiler", 0x0cu},
    {"tint", 0x12u},
    {"vinyls", 0x28u},
};
static_assert(sizeof(partSlotCatalog) == kPartSlotCount * sizeof(PartSlotRecord));
#endif

const PartSlotRecord* PartSlotRecords() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const PartSlotRecord*>(NFS_DATA(0x008f5580u));
#else
    return partSlotCatalog;
#endif
}

}  // namespace

// 0x00577590. An alternate name of null accepts any second name.
// Read the alternate and the result at their original points after comparison.
void* NFS_THISCALL Lookup_577590(void* /*self*/, const char* first, const char* second) {
    const auto* const records = MarkerKindRecords();
    for (unsigned i = 0; i < kMarkerKindCount; ++i) {
        const auto& record = records[i];
        if (::nfs::str::CompareNoCase(first, record.name) != 0) continue;

        const char* const alternate = record.alternate;
        if (alternate == nullptr || ::nfs::str::CompareNoCase(second, alternate) == 0) {
            return reinterpret_cast<void*>(record.kind);
        }
    }
    return nullptr;
}

// 0x00577640. The original reads a name at 0x00577650 and its matching
// slot at 0x00577670. Compare the names exactly, including case.
void* Lookup_577640(const char* name) {
    const auto* const records = PartSlotRecords();
    for (unsigned i = 0; i < kPartSlotCount; ++i) {
        const auto& record = records[i];
        if (::nfs::str::Compare(name, record.name) == 0) {
            return reinterpret_cast<void*>(record.slot);
        }
    }
    return nullptr;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00575aa0, nfs::frontend::FindBreak_575aa0);
NFS_DIAGNOSTIC_CODE(0x00575aa0, nfs::frontend::FindBreak_575aa0);
NFS_BIND_CODE(0x00575ae0, nfs::frontend::EndOf_575ae0);
NFS_DIAGNOSTIC_CODE(0x00575ae0, nfs::frontend::EndOf_575ae0);
NFS_BIND_CODE(0x00576340, nfs::frontend::DefaultUnlockData);
NFS_DIAGNOSTIC_CODE(0x00576340, nfs::frontend::DefaultUnlockData);
NFS_BIND_CODE(0x005763c0, nfs::frontend::Store_5763c0);
NFS_DIAGNOSTIC_CODE(0x005763c0, nfs::frontend::Store_5763c0);
NFS_BIND_CODE(0x00576410, nfs::frontend::Bump_576410);
NFS_DIAGNOSTIC_CODE(0x00576410, nfs::frontend::Bump_576410);
NFS_BIND_CODE(0x00576470, nfs::frontend::AnySet_576470);
NFS_DIAGNOSTIC_CODE(0x00576470, nfs::frontend::AnySet_576470);
NFS_BIND_CODE(0x00576560, nfs::frontend::Check_576560);
NFS_DIAGNOSTIC_CODE(0x00576560, nfs::frontend::Check_576560);
NFS_BIND_CODE(0x005765a0, nfs::frontend::Check_5765a0);
NFS_DIAGNOSTIC_CODE(0x005765a0, nfs::frontend::Check_5765a0);
NFS_BIND_CODE(0x005765f0, nfs::frontend::Check_5765f0);
NFS_DIAGNOSTIC_CODE(0x005765f0, nfs::frontend::Check_5765f0);
NFS_BIND_CODE(0x00576630, nfs::frontend::Check_576630);
NFS_DIAGNOSTIC_CODE(0x00576630, nfs::frontend::Check_576630);
NFS_BIND_CODE(0x00576670, nfs::frontend::Check_576670);
NFS_DIAGNOSTIC_CODE(0x00576670, nfs::frontend::Check_576670);
NFS_BIND_CODE(0x005766e0, nfs::frontend::Check_5766e0);
NFS_DIAGNOSTIC_CODE(0x005766e0, nfs::frontend::Check_5766e0);
NFS_BIND_CODE(0x00576700, nfs::frontend::Any_576700);
NFS_DIAGNOSTIC_CODE(0x00576700, nfs::frontend::Any_576700);
NFS_BIND_CODE(0x00576790, nfs::frontend::Any_576790);
NFS_DIAGNOSTIC_CODE(0x00576790, nfs::frontend::Any_576790);
NFS_BIND_CODE(0x00576800, nfs::frontend::Match_576800);
NFS_DIAGNOSTIC_CODE(0x00576800, nfs::frontend::Match_576800);
NFS_BIND_CODE(0x00576870, nfs::frontend::Clear_576870);
NFS_DIAGNOSTIC_CODE(0x00576870, nfs::frontend::Clear_576870);
NFS_BIND_CODE(0x00576a20, nfs::frontend::Allowed_576a20);
NFS_DIAGNOSTIC_CODE(0x00576a20, nfs::frontend::Allowed_576a20);
NFS_BIND_CODE(0x00576ad0, nfs::frontend::Known_576ad0);
NFS_DIAGNOSTIC_CODE(0x00576ad0, nfs::frontend::Known_576ad0);
NFS_BIND_CODE(0x00576b30, nfs::frontend::Allowed_576b30);
NFS_DIAGNOSTIC_CODE(0x00576b30, nfs::frontend::Allowed_576b30);
NFS_BIND_CODE(0x00577590, nfs::frontend::Lookup_577590);
NFS_DIAGNOSTIC_CODE(0x00577590, nfs::frontend::Lookup_577590);
NFS_BIND_CODE(0x00577640, nfs::frontend::Lookup_577640);
NFS_DIAGNOSTIC_CODE(0x00577640, nfs::frontend::Lookup_577640);
