#pragma once

#include "core/original.h"

namespace nfs::ai {

struct __attribute__((may_alias)) VehicleNosPotentialResult {
    float minimum;
    float maximum;
};
static_assert(sizeof(VehicleNosPotentialResult) == 8);

class VehicleNosPotential {
public:
    // Writes minimum before the second vehicle callback, then maximum.
    static VehicleNosPotentialResult* Query(VehicleNosPotentialResult* output, void* vehicle)
        __attribute__((noipa, force_align_arg_pointer));
    // 4077D0: TC1, RET4, full EAX is the original output pointer.
    static VehicleNosPotentialResult* NFS_THISCALL QueryNative(
        VehicleNosPotentialResult* output, void* vehicle)
        __attribute__((noipa, force_align_arg_pointer));
};

}  // namespace nfs::ai
