#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Measure how far the career has got, and answer six bytes with it.
//
// 0x005A8780 ends on `ret 0x4` and never reads ecx before writing it (the
// first instruction after the frame is `mov ecx,ds:0x0091E00C`), so it is
// stdcall with a single stack word -- the place the six bytes go. The word is
// read back at 0x005A8A6F, out of the same slot the frame left it in.
//
// It counts four things and then folds three of them together:
//
//   -- the pursuit room. Ten statistics are read out of the profile block at
//      +0x90E0, each answering a level between zero and fifteen, and what is
//      summed is what is LEFT of fifteen (0x005A89A7). Fifteen levels times
//      ten statistics would be a hundred and fifty, but the scale used is
//      1/140 (0x008970EC), so a full sheet reads past a hundred and the byte
//      that comes out of it is not a percentage of anything reachable;
//   -- the milestones. Sixteen tiers, each asking the collection at
//      0x0091E004 for its group and then walking the group's two value lists.
//      Every entry that answers the claim test at 0x005DCA70 with mask 2 adds
//      one, and the length of both lists adds to the divisor;
//   -- the records. The profile at 0x0091E00C carries a count at +0xA4 and an
//      array of twenty-byte records at +0xA8; a record whose byte at +8 is 4
//      adds one to the same pair of sums as the milestones;
//   -- the cars. Every entry of the collection at 0x0091E004 whose name is not
//      '19.8.31' and which passes the two flag reads is counted, and the ones
//      that also answer the claim test with mask 1 are counted separately.
//      Those two counters go out as bytes four and five untouched, and their
//      ratio is the third percentage.
//
// The answer is packed as four percentages and the two counters:
//
//   +0  the weighted total, 0.1 * pursuit + 0.7 * milestones + 0.2 * cars
//       (0x008942D8, 0x008A2A40, 0x00898DC8; the order of the three products
//       is the order the original adds them in);
//   +1  the milestone percentage;
//   +2  the pursuit percentage;
//   +3  the car percentage;
//   +4  cars counted;
//   +5  cars claimed.
//
// The original assembles the six bytes in its own frame and copies them out as
// one dword and one word (0x005A8A7B, 0x005A8A83); that is what the two stores
// below are.
//
// Every one of the four sums is held in a four-byte slot, so each `fstp`
// narrows it -- but every value they ever hold is a whole number well inside
// what a float carries exactly, so the narrowing cannot move a bit and the
// sums are written as plain floats. The three divisions and every product
// above them stay eighty bits wide, because that is where the original leaves
// them: nothing is stored between the `fdivp` and the call that truncates it.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline float ConstantF(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline double ConstantD(unsigned address) {
    return *reinterpret_cast<const double*>(address);
}


// The profile, and the collection the milestones and the cars live in.
constexpr auto kCollection = [] { return ::nfs::race::PublishedRaceDatabase::Address(); };
constexpr auto kSession = NFS_DATA_LOCATION(bss_0091CF90);
constexpr auto kShowHidden = NFS_DATA_LOCATION(data_008F8718);

// 0x005E3980 `ret 0x4` -- replaced by nfs::sweep09::FindByAttribValue_5e3980.
using GroupOfTierFn = void* NFS_THISCALL(void* collection, unsigned tier);
constexpr unsigned kGroupOfTier = 0x005e3980u;

// 0x005DCF60 and 0x005DCF70, five bytes of `jmp` apiece. Both are replaced by
// nfs::attrib::ValueCount<key>, which is thiscall with nothing on the stack.
using ValueCountFn = unsigned NFS_THISCALL(void* group);
constexpr unsigned kFirstListCount = 0x005dcf60u;
constexpr unsigned kSecondListCount = 0x005dcf70u;

// 0x00601020 and 0x00601060 `ret 0x4`. Both forward ecx untouched into
// 0x00454810, whose object is the collection, so both are thiscall with the
// index on the stack. Neither is ours.
using ListEntryFn = unsigned NFS_THISCALL(void* group, unsigned index);
constexpr unsigned kFirstListEntry = 0x00601020u;
constexpr unsigned kSecondListEntry = 0x00601060u;

// 0x005DCA70 `ret 0x8` -- replaced by nfs::frontend::TestOrClaim_5dca70.
using ClaimFn = bool NFS_THISCALL(void* collection, unsigned key, unsigned mask);
constexpr unsigned kClaim = 0x005dca70u;

// 0x005DC920 `mov eax,[ecx+0x4]; add eax,[ecx]; ret` -- replaced by
// nfs::sweep09::SumFields04.
using CarCountFn = unsigned NFS_THISCALL(void* collection);
constexpr unsigned kCarCount = 0x005dc920u;

// 0x005DC930 `ret 0x4` -- replaced by nfs::frontend::SlotAt_5dc930.
using CarAtFn = void* NFS_THISCALL(void* collection, unsigned index);
constexpr unsigned kCarAt = 0x005dc930u;

// The four readers on a car entry. All thiscall with nothing on the stack;
// only the flag read is ours.
using NameFn = const char* NFS_THISCALL(void* car);
constexpr unsigned kName = 0x005fba70u;
using HiddenFn = bool NFS_THISCALL(void* car);
constexpr unsigned kHidden = 0x005fc1f0u;
using OwnedFlagFn = unsigned char NFS_THISCALL(const void* car);
constexpr unsigned kOwnedFlag = 0x005fc180u;  // nfs::attrib::ReadFlag_5fc180
using KeyFn = unsigned NFS_THISCALL(void* car);
constexpr unsigned kKey = 0x005fab40u;

// 0x00460D20 -- replaced by nfs::str::Compare, hence CodeAt.
using CompareFn = int(const char* left, const char* right);
constexpr unsigned kCompare = 0x00460d20u;

// 0x005A3C30 `ret 0x8` -- replaced by
// nfs::attrib::PursuitLevelOfStat_5a3c30.
using PursuitLevelFn = int NFS_THISCALL(void* stats, int which,
                                        unsigned char lifetime);
constexpr unsigned kPursuitLevel = 0x005a3c30u;

constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);         // 1.0f
constexpr auto kPursuitScale = NFS_DATA_LOCATION(sharedFloat0p007142857);  // 1/140
constexpr auto kHundred = NFS_DATA_LOCATION(earlySharedFloatHundred);     // 100.0f
constexpr auto kCarWeight = NFS_DATA_LOCATION(sharedDoubleOneFifth);   // 0.2
constexpr auto kPursuitWeight = NFS_DATA_LOCATION(rdata_008942D8);  // 0.1
constexpr auto kMilestoneWeight = NFS_DATA_LOCATION(rdata_008A2A40);  // 0.7

}  // namespace

// 0x005A8780: `Answer* MeasureCompletion(Answer* answer)`.
//
// The answer buffer comes back in eax: the epilogue re-reads the argument
// (`mov eax,DWORD PTR [esp+0x38]` at 0x005A8A6F) and leaves it there, and the
// caller at 0x005324C0 reads it straight away -- `movzx ecx,BYTE PTR [eax+0x1]`
// on the milestone byte. Declared void, our body left whatever GCC happened to
// have in eax; `make retval` named it.
void* NFS_STDCALL MeasureCompletion_5a8780(void* answer) {
    unsigned char cars_counted = 0;  // 0x005A8789
    unsigned char cars_claimed = 0;  // 0x005A878E
    float tier_total = 0.0f;         // 0x005A8793
    float tier_hits = 0.0f;          // 0x005A879B
    float pursuit_room = 0.0f;       // 0x005A87CD
    float record_hits = 0.0f;        // 0x005A87C5

    const unsigned record_count =
        ::nfs::attrib::GameplayManager::ReadMilestoneCount(
            ::nfs::attrib::GameplayManager::Current());
    const float record_total = static_cast<float>(record_count);

    // -- the sixteen tiers (0x005A87E0). Both value lists of every tier's
    //    group count towards the divisor; the entries that answer the claim
    //    test count towards the dividend.
    for (unsigned tier = 1u; tier <= 0x10u; ++tier) {
        void* const group =
            ::nfs::CodeAt<GroupOfTierFn>(kGroupOfTier)(Global<void*>(NFS_LOCATION_ADDRESS(kCollection)), tier);

        const unsigned first = ::nfs::CodeAt<ValueCountFn>(kFirstListCount)(group);
        for (unsigned index = 0u; index < first; ++index) {
            const unsigned key =
                ::nfs::CodeAt<ListEntryFn>(kFirstListEntry)(group, index);
            if (::nfs::CodeAt<ClaimFn>(kClaim)(Global<void*>(NFS_LOCATION_ADDRESS(kCollection)), key, 2u)) {
                tier_hits += ConstantF(NFS_LOCATION_ADDRESS(kOne));
            }
        }

        const unsigned second = ::nfs::CodeAt<ValueCountFn>(kSecondListCount)(group);
        for (unsigned index = 0u; index < second; ++index) {
            const unsigned key =
                ::nfs::CodeAt<ListEntryFn>(kSecondListEntry)(group, index);
            if (::nfs::CodeAt<ClaimFn>(kClaim)(Global<void*>(NFS_LOCATION_ADDRESS(kCollection)), key, 2u)) {
                tier_hits += ConstantF(NFS_LOCATION_ADDRESS(kOne));
            }
        }

        tier_total += static_cast<float>(second + first);
    }

    // -- the cars (0x005A88A3). The count is asked for again at the foot of
    //    every turn, which is what the two calls are.
    if (::nfs::CodeAt<CarCountFn>(kCarCount)(Global<void*>(NFS_LOCATION_ADDRESS(kCollection))) != 0u) {
        unsigned index = 0u;
        do {
            void* const car =
                ::nfs::CodeAt<CarAtFn>(kCarAt)(Global<void*>(NFS_LOCATION_ADDRESS(kCollection)), index);
            const char* const name = ::nfs::CodeAt<NameFn>(kName)(car);
            if (::nfs::CodeAt<CompareFn>(kCompare)(
                    name, reinterpret_cast<const char*>(NFS_AT(rdata_008A0498))) != 0) {
                const bool visible = Global<unsigned char>(NFS_LOCATION_ADDRESS(kShowHidden)) != 0 ||
                                     !::nfs::CodeAt<HiddenFn>(kHidden)(car);
                if (visible && ::nfs::CodeAt<OwnedFlagFn>(kOwnedFlag)(car) != 0) {
                    ++cars_counted;
                    const unsigned key = ::nfs::CodeAt<KeyFn>(kKey)(car);
                    if (::nfs::CodeAt<ClaimFn>(kClaim)(Global<void*>(NFS_LOCATION_ADDRESS(kCollection)), key,
                                                       1u)) {
                        ++cars_claimed;
                    }
                }
            }
            ++index;
        } while (index < ::nfs::CodeAt<CarCountFn>(kCarCount)(Global<void*>(NFS_LOCATION_ADDRESS(kCollection))));
    }

    // -- the records (0x005A8933). The guard is `0.0f < total` written the way
    //    MSVC writes it, with the constant on the left; the loop below it is a
    //    do/while, so the guard is the only thing keeping an empty array out.
    if (ConstantF(NFS_AT(sharedFloatZero)) < record_total) {
        unsigned index = 0u;
        do {
            void* const record =
                ::nfs::attrib::GameplayManager::Current()->GetMilestone(index);
            if (At<unsigned char>(record, 0x8) == 4u) {
                record_hits += ConstantF(NFS_LOCATION_ADDRESS(kOne));
            }
            ++index;
        } while (static_cast<float>(index) < record_total);
    }

    // -- the pursuit sheet (0x005A8990). What is summed is the room left of
    //    fifteen, and a level above fifteen adds nothing rather than taking
    //    away.
    for (unsigned which = 0u; which < 10u; ++which) {
        unsigned char* const stats =
            static_cast<unsigned char*>(At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kSession)), 0x10)) + 0x90e0;
        const int room = 0xf - ::nfs::CodeAt<PursuitLevelFn>(kPursuitLevel)(
                                   stats, static_cast<int>(which), 1u);
        if (room >= 0) {
            pursuit_room += static_cast<float>(room);
        }
    }

    // -- the three percentages, each truncated to a byte (0x005A89C6).
    const unsigned char pursuit_pct = static_cast<unsigned char>(::nfs::math::IntegerConversion::ToInt32(
        static_cast<long double>(pursuit_room) * ConstantF(NFS_LOCATION_ADDRESS(kPursuitScale)) *
        ConstantF(NFS_LOCATION_ADDRESS(kHundred))));

    const long double claimed = static_cast<long double>(record_hits) +
                                static_cast<long double>(tier_hits);
    const long double offered = static_cast<long double>(record_total) +
                                static_cast<long double>(tier_total);
    const unsigned char milestone_pct = static_cast<unsigned char>(
        ::nfs::math::IntegerConversion::ToInt32(claimed / offered * ConstantF(NFS_LOCATION_ADDRESS(kHundred))));

    const unsigned char car_pct = static_cast<unsigned char>(::nfs::math::IntegerConversion::ToInt32(
        static_cast<long double>(cars_claimed) /
        static_cast<long double>(cars_counted) * ConstantF(NFS_LOCATION_ADDRESS(kHundred))));

    // -- and the weighted total on top of them (0x005A8A29).
    const unsigned char overall = static_cast<unsigned char>(::nfs::math::IntegerConversion::ToInt32(
        static_cast<long double>(car_pct) * ConstantD(NFS_LOCATION_ADDRESS(kCarWeight)) +
        static_cast<long double>(pursuit_pct) * ConstantD(NFS_LOCATION_ADDRESS(kPursuitWeight)) +
        static_cast<long double>(milestone_pct) * ConstantD(NFS_LOCATION_ADDRESS(kMilestoneWeight))));

    At<unsigned>(answer, 0x0) = static_cast<unsigned>(overall) |
                               (static_cast<unsigned>(milestone_pct) << 8) |
                               (static_cast<unsigned>(pursuit_pct) << 16) |
                               (static_cast<unsigned>(car_pct) << 24);
    At<unsigned short>(answer, 0x4) = static_cast<unsigned short>(
        static_cast<unsigned>(cars_counted) | (static_cast<unsigned>(cars_claimed) << 8));
    return answer;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a8780, nfs::frontend::MeasureCompletion_5a8780);
NFS_DIAGNOSTIC_CODE(0x005a8780, nfs::frontend::MeasureCompletion_5a8780);
