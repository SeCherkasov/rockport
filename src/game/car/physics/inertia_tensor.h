#pragma once

#include "core/original.h"

namespace nfs::car {
void NFS_THISCALL BuildInverseWorldTensor(void*, void*, float*);

// Principal moments of inertia; the world inverse is built in caller storage.
struct __attribute__((may_alias)) InertiaTensor {
    union { float x; float field_0; };
    union { float y; float field_4; };
    union { float z; float field_8; };

    void BuildWorldInverse(void* basis, float* output) const;

private:
    void BuildWorldInverseArguments(void* const& basis,
                                     float* const& output) const;
    friend void NFS_THISCALL BuildInverseWorldTensor(void*, void*, float*);
};
static_assert(sizeof(InertiaTensor) == 12);
}  // namespace nfs::car
