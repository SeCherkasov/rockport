#pragma once

#include "core/original.h"

namespace nfs::car {
int NFS_THISCALL ProjectContactImpulse(const float*, const float*, float,
                                      const float*, float*);

// Two response coefficients carried by each world contact at +0x18.
struct __attribute__((may_alias)) ContactLimits {
    float responseScale;
    float saturationScale;

    int Project(const float* velocity, float distance,
                const float* normal, float* output) const;

private:
    int ProjectArguments(const float* const& velocity, float& distance,
                         const float* const& normal, float*& output) const;
    friend int NFS_THISCALL ProjectContactImpulse(
        const float*, const float*, float, const float*, float*);
};
static_assert(sizeof(ContactLimits) == 8);
}  // namespace nfs::car
