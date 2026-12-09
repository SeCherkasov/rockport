#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::car {
// One observed culling record. The allocation and lifetime of the containing
// record sequence are outside the two operations represented here.
struct CarPartCuller {
    float position[3];
    unsigned char unk_0c[0x0c];
    unsigned char visibility;
    unsigned char unk_19[7];

    struct __attribute__((may_alias)) InitializationArguments {
        volatile unsigned index;
        const float* volatile source;
    };

    void InitializePart(InitializationArguments& arguments);
    unsigned char PartVisibility(unsigned index) const;
    static void NFS_THISCALL InitializePartEntry(void*, unsigned, const float*);
    static unsigned char NFS_THISCALL PartVisibilityEntry(void*, unsigned);

private:
    CarPartCuller& PartAt(unsigned index);
};
static_assert(sizeof(CarPartCuller) == 0x20);
static_assert(offsetof(CarPartCuller, position) == 0);
static_assert(offsetof(CarPartCuller, visibility) == 0x18);
static_assert(sizeof(CarPartCuller::InitializationArguments) == 8);
static_assert(offsetof(CarPartCuller::InitializationArguments, source) == 4);
}  // namespace nfs::car
