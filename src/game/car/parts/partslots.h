#pragma once

#include "core/original.h"
#include "game/car/original_data/objects.h"

// The car part slot table: 87 entries in .data at 0x009053E0, twelve bytes
// each. Every name a car's model data can hang a piece of geometry on — body
// panels, windows, brakes, lights, wheels — plus the damage states of each and
// a handful of weight-reduction upgrades.
//
// The module is named for what the entries are, not from anything in the
// binary: nothing here carries an EA name.

namespace nfs::car {

// One slot. Index and name are static data; only the hash is built at startup.
using PartSlot = ::nfs::copy::CarPartSlotRow;

inline constexpr unsigned kSlotCount = sizeof(::nfs::copy::CarPartSlotRows) / sizeof(PartSlot);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
inline constexpr auto& kSlots = ::nfs::copy::group_009053E0;
#else
inline PartSlot* const kSlots = reinterpret_cast<PartSlot*>(NFS_AT_INT(data_009053E0));
#endif

}  // namespace nfs::car
