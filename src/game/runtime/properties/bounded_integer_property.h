#pragma once

#include "core/field.h"
#include "core/original.h"

namespace nfs::runtime {

// A borrowed integer cell; this policy does not describe its enclosing object.
struct BoundedIntegerPolicy {
    unsigned fieldOffset;
    int minimum;
    int maximum;
};

struct BoundedIntegerProperty {
    static int Store(void* storage, int value, BoundedIntegerPolicy policy) {
        if (value < policy.minimum) value = policy.minimum;
        else if (value > policy.maximum) value = policy.maximum;
        StoreWord(storage, policy.fieldOffset, value);
        return value;
    }

    // Preserve the distinct native entry identities and the full stored reply.
    template<unsigned Identity>
    static int NFS_THISCALL StoreNative(void* storage, int value)
        __attribute__((no_icf, force_align_arg_pointer));
};

}  // namespace nfs::runtime
