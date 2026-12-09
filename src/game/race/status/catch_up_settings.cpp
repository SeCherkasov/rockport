#include "game/race/parameters/race_parameters.h"
#include "game/string/numbers/number_list.h"
// 0x005FFCC0 -- the settings block filled out of the remembered record.

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/race/status/race_status.h"



// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.




namespace nfs::race {
namespace {


// 0x005FC920 and 0x005FC980 -- thiscall, no stack arguments, bare `ret`. Each
// reads one attribute of the record and ends on `fld DWORD PTR [eax]`, so the
// answer is four bytes wide and `float` says so honestly.

// 0x005FC8C0 and 0x005FC860 -- the same shape, but the attribute holds a
// pointer and the body ends on `mov eax,[eax]`. That it is text is settled by
// its consumer, which measures it with bStrLen at 0x005E8CCB.

// 0x005E8CC0 -- cdecl, three arguments, bare `ret`: a list written as text
// read out into an array, at most as many as the third argument allows, and
// the answer is how many were read.

// The record the session remembered, put there by 0x006031F0.

// How many entries each of the two lists may hold, 0x005FFCF9.
constexpr unsigned kListRoom = 0xbu;

}  // namespace

// 0x005FFCC0, thiscall, no stack arguments, bare `ret`.
//
// With a record in hand the block is filled from it: two plain values, then
// two lists read out of text, each list's length kept beside it. Without one
// the whole block is given fixed words instead -- two entries in each list,
// both of them the same -- and the two plain values become 0x3851B717 and
// 0x3A83126F.
//
// Those fixed words go in through StoreWord and not through an assignment of
// a word to the field, because the very same four bytes are written as a
// float on the other path: two types at one address is what -O3 is allowed to
// reorder, and the copy through memcpy is what takes the right away.
//
// The order of the two list reads is the original's: the second list's text
// is fetched first (0x005FC8C0) and used last, and the count of the first is
// stored between the two calls (0x005FFD12).
void RaceStatus::InitializeCatchUp() {
    const auto* const record = static_cast<const RaceParameters*>(parameters);
    if (record == nullptr) {
        ::nfs::StoreWord(&catchUp.factor.samples[1], 0u, 0x3e4ccccdu);
        ::nfs::StoreWord(&catchUp.factor.samples[0], 0u, 0x3e4ccccdu);
        ::nfs::StoreWord(&catchUp.integralGain, 0u, 0x3851b717u);
        ::nfs::StoreWord(&catchUp.derivativeGain, 0u, 0x3a83126fu);
        ::nfs::StoreWord(&catchUp.factor.count, 0u, 2u);
        ::nfs::StoreWord(&catchUp.divisor.count, 0u, 2u);
        ::nfs::StoreWord(&catchUp.divisor.samples[1], 0u, 0x447a0000u);
        ::nfs::StoreWord(&catchUp.divisor.samples[0], 0u, 0x447a0000u);
        return;
    }

    catchUp.integralGain = record->CatchUpIntegral();
    catchUp.derivativeGain = record->CatchUpDerivative();

    const char* const second = record->CatchUpSpread();
    const char* const first = record->CatchUpSkill();

    catchUp.factor.count = ::nfs::str::numbers::NumberList::Parse(
        first, &catchUp.factor.samples[0], kListRoom);
    catchUp.divisor.count = ::nfs::str::numbers::NumberList::Parse(
        second, &catchUp.divisor.samples[0], kListRoom);
}

}  // namespace nfs::race

