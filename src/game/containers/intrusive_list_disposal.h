#pragma once

#include "game/containers/linked_list.h"

namespace nfs::containers {

// Borrowed sentinel for objects whose intrusive hook follows their vtable word.
struct __attribute__((may_alias)) IntrusiveObjectList {
    RingLinks head;

    // Unlink before virtual deletion, then restart from the current first hook.
    RingLinks* __attribute__((force_align_arg_pointer)) Clear();
};
static_assert(sizeof(IntrusiveObjectList) == 8);
static_assert(offsetof(IntrusiveObjectList, head) == 0);

}  // namespace nfs::containers
