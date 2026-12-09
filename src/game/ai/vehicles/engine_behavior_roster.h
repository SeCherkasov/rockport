#pragma once

#include <cstddef>

namespace nfs::ai {

struct EngineBehaviorRow {
    unsigned driverKind;
    unsigned vehicleKind;
    unsigned behavior;
};
static_assert(sizeof(EngineBehaviorRow) == 0x0c);
static_assert(offsetof(EngineBehaviorRow, vehicleKind) == 0x04);
static_assert(offsetof(EngineBehaviorRow, behavior) == 0x08);

using EngineBehaviorRows = EngineBehaviorRow[9];

namespace detail {
extern EngineBehaviorRows engineBehaviorRows;
}

inline EngineBehaviorRows& EngineBehaviorRoster() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::engineBehaviorRows;
#else
    return *reinterpret_cast<EngineBehaviorRows*>(0x008f8890u);
#endif
}

}  // namespace nfs::ai
