#pragma once

#include "core/original.h"

namespace nfs::car {
struct RigidBodyState;

class RigidBodyStateSlots {
public:
    static RigidBodyState*** NFS_THISCALL Acquire(RigidBodyState*** destination);
    static void InitializeStaticRecords();
};
}  // namespace nfs::car
