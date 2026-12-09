#include "game/car/parts/car_part_texture_names.h"
#include "game/car/original_data/car_resource_slots.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/frontend/garage/carpart_catalogue.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str
namespace nfs::math {
unsigned RandomBelow(unsigned bound);
}  // namespace nfs::math
// RideInfo random paint selection, zWorld.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// 0x00751670 -- thiscall, four stack arguments, `ret 0x10`.
using PartCountFn = int NFS_THISCALL(void* self, int model, int slot,
                                     unsigned key, int variant);
// 0x0045DA30 -- math::RandomBelow, cdecl, one unsigned argument.
using RandomFn = unsigned(unsigned bound);
using NextOfFn = void* NFS_THISCALL(void* self, int model, int slot,
                                    unsigned key, void* after, int variant);
// 0x00460BF0 -- bStringHash. cdecl, one argument, `ret`.
using StringHashFn = unsigned(const char* text);
// 0x0074D070 -- thiscall, no stack arguments, `ret`.
using KeyOfFn = unsigned NFS_THISCALL(void* self);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00759800 -- pick the last entry of the owner's chain, refresh, reset the
// grid of per-slot bytes, and drop one flag when the current pick is a caliper.
//
// thiscall, no stack arguments, `ret`.
//
// The chain is walked by asking the registry at 0x009B26A8 for the first entry
// of kind 0x4C and then stepping one entry at a time. The step count is the
// chain's own count plus one, and the walk keeps only the final answer: the
// step past the end answers null, and null is what lands in +0x178 for an
// empty chain. That extra step is the original's, not a miscount -- it is why
// the count is incremented before the comparison against zero.
//
//     +0x000  the owner every query is made against
//     +0x178  the entry the walk ended on
//     +0x17C  cleared
//     +0x274  139 bytes set to 0x01, the per-slot grid
//     +0x2B6  one byte of that grid, cleared again below
//     +0x300  the current pick
//
// The grid is filled by `rep stos` of 34 words plus a word plus a byte. It is
// written out store by store to retain the original write widths.
//
// The tail is a loop over 0x8B slots whose body the original guarded with
// `ebx == 0x42` -- everything the body reads is loop-invariant, so the loop
// runs 139 times and does something exactly once. It is written here as that
// one thing. The pick counts as a caliper when it is of kind 0x4C and its key
// is the hash of "CALIPER"; the flag also drops for kind 0x42 regardless.
// ---------------------------------------------------------------------------
void NFS_THISCALL RideInfo::SetRandomPaint(RideInfo* self) {
    auto* const ride = self;
    void* const registry = reinterpret_cast<void*>(NFS_AT(carPartTableCatalog));

    const unsigned count = static_cast<unsigned>(::nfs::Named<PartCountFn>(
        &::nfs::frontend::CarPartCatalogue::CountParts)(
            registry, At<int>(self, 0x00), 0x4c, 0u, -1));
    const int steps = static_cast<int>(
        ::nfs::Named<RandomFn>(&::nfs::math::RandomBelow)(count) + 1u);

    void* found = nullptr;
    if (steps > 0) {
        int left = steps;
        do {
            found = ::nfs::Named<NextOfFn>(
                &::nfs::frontend::CarPartDatabase_NewGetCarPart)(
                    registry, At<int>(self, 0x00), 0x4c, 0u, found, -1);
            --left;
        } while (left != 0);
    }
    ride->field_178 = found;

    RideInfo::UpdatePartsEnabled(self);
    ride->field_17c = 0;

    unsigned char* const banks = reinterpret_cast<unsigned char*>(self) + 0x274;
    At<unsigned>(banks, 0x00) = 0x01010101u;
    At<unsigned>(banks, 0x04) = 0x01010101u;
    At<unsigned>(banks, 0x08) = 0x01010101u;
    At<unsigned>(banks, 0x0c) = 0x01010101u;
    At<unsigned>(banks, 0x10) = 0x01010101u;
    At<unsigned>(banks, 0x14) = 0x01010101u;
    At<unsigned>(banks, 0x18) = 0x01010101u;
    At<unsigned>(banks, 0x1c) = 0x01010101u;
    At<unsigned>(banks, 0x20) = 0x01010101u;
    At<unsigned>(banks, 0x24) = 0x01010101u;
    At<unsigned>(banks, 0x28) = 0x01010101u;
    At<unsigned>(banks, 0x2c) = 0x01010101u;
    At<unsigned>(banks, 0x30) = 0x01010101u;
    At<unsigned>(banks, 0x34) = 0x01010101u;
    At<unsigned>(banks, 0x38) = 0x01010101u;
    At<unsigned>(banks, 0x3c) = 0x01010101u;
    At<unsigned>(banks, 0x40) = 0x01010101u;
    At<unsigned>(banks, 0x44) = 0x01010101u;
    At<unsigned>(banks, 0x48) = 0x01010101u;
    At<unsigned>(banks, 0x4c) = 0x01010101u;
    At<unsigned>(banks, 0x50) = 0x01010101u;
    At<unsigned>(banks, 0x54) = 0x01010101u;
    At<unsigned>(banks, 0x58) = 0x01010101u;
    At<unsigned>(banks, 0x5c) = 0x01010101u;
    At<unsigned>(banks, 0x60) = 0x01010101u;
    At<unsigned>(banks, 0x64) = 0x01010101u;
    At<unsigned>(banks, 0x68) = 0x01010101u;
    At<unsigned>(banks, 0x6c) = 0x01010101u;
    At<unsigned>(banks, 0x70) = 0x01010101u;
    At<unsigned>(banks, 0x74) = 0x01010101u;
    At<unsigned>(banks, 0x78) = 0x01010101u;
    At<unsigned>(banks, 0x7c) = 0x01010101u;
    At<unsigned>(banks, 0x80) = 0x01010101u;
    At<unsigned>(banks, 0x84) = 0x01010101u;
    At<unsigned short>(banks, 0x88) = 0x0101u;
    At<unsigned char>(banks, 0x8a) = 0x01u;

    const unsigned caliper = ::nfs::Named<StringHashFn>(&::nfs::str::Hash)(
        reinterpret_cast<const char*>(NFS_AT(brakeCaliperPartName)));
    void* const pick = At<void*>(self, 0x300);
    bool matches = false;
    if (pick != nullptr && At<unsigned char>(pick, 0x04) == 0x4c) {
        matches = ::nfs::CodeAt<KeyOfFn>(0x0074d070u)(pick) == caliper;
    }
    if (pick != nullptr &&
        (At<unsigned char>(pick, 0x04) == 0x42 || matches)) {
        ride->field_2b6 = 0;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00759800, nfs::frontend::RideInfo::SetRandomPaint);
NFS_DIAGNOSTIC_CODE(0x00759800, nfs::frontend::RideInfo::SetRandomPaint);
