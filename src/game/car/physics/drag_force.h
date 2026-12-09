#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {
float* NFS_THISCALL CalculateDragForce(float*, const float*, const float*, const float*, float);

// Caller-owned output of the aerodynamic force calculation.
struct __attribute__((may_alias)) DragForce {
    float x, y, z;
    void Calculate(const float* velocity, const float* coefficients,
                   const float* projectedArea, float density);

private:
    void CalculateArguments(const float*& velocity, const float* const& coefficients,
                            const float* const& projectedArea, const float& density);
    friend float* NFS_THISCALL CalculateDragForce(
        float*, const float*, const float*, const float*, float);
};
static_assert(sizeof(DragForce) == 12);
static_assert(offsetof(DragForce, z) == 8);
}  // namespace nfs::car
