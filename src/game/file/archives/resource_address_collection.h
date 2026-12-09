#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::file {

// The three original stack cells, borrowed rather than copied. Registry
// callbacks and output stores can change cells that later stages must reread.
struct __attribute__((may_alias)) ResourceAddressArguments {
    void* owner;
    unsigned* output;
    int index;
};
static_assert(sizeof(ResourceAddressArguments) == 12);
static_assert(offsetof(ResourceAddressArguments, output) == 4);
static_assert(offsetof(ResourceAddressArguments, index) == 8);

class ResourceAddressCollection final {
public:
    __attribute__((noipa)) static int AppendReferenceBorrowed(
        const ResourceAddressArguments* arguments);
    static int NFS_THISCALL ContainsReference(void* window, void* reference);
    __attribute__((noipa)) static int AppendTwoBanksBorrowed(
        const ResourceAddressArguments* arguments);
    __attribute__((noipa)) static int AppendOwnedListsBorrowed(
        const ResourceAddressArguments* arguments);
};

}  // namespace nfs::file
