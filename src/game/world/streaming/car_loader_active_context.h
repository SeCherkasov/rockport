#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::world {

// One frame in the loader's borrowed active-context stack. Enter/Leave do
// not own the context and do not add automatic destruction or validation.
struct __attribute__((may_alias)) CarLoaderActiveContext {
    void* volatile previous;

    static CarLoaderActiveContext* NFS_THISCALL Enter(
        CarLoaderActiveContext* frame, void* context);
    static void* NFS_THISCALL Leave(CarLoaderActiveContext* frame);
};
static_assert(offsetof(CarLoaderActiveContext, previous) == 0);
static_assert(sizeof(CarLoaderActiveContext) == 4);

}  // namespace nfs::world
