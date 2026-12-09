#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::car {

// The observed nine-byte result prefix; callers also use twelve-byte scratch.
struct __attribute__((may_alias)) VehicleGripResult {
    float tireGrip;
    float loadedGrip;
    unsigned char valid;
};
static_assert(offsetof(VehicleGripResult, tireGrip) == 0);
static_assert(offsetof(VehicleGripResult, loadedGrip) == 4);
static_assert(offsetof(VehicleGripResult, valid) == 8);

class VehicleGripQuery {
public:
    // A normal caller owns a private vehicle/scale cell. Only the observed
    // result prefix is written, including when storage aliases public inputs.
    static VehicleGripResult* Measure(void* storage, void* vehicle);

    // Native TC1: actual S4 becomes the raw body-specification scale. EAX is
    // storage, ECX the entry exception-chain head, EDX the final provider reply.
    static void* NFS_THISCALL ConstructEntry(void*, void*)
        __attribute__((naked, noipa));

private:
    static unsigned long long MeasureBorrowed(void*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
};

}  // namespace nfs::car
