#pragma once

#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"

#include <cstddef>

namespace nfs::race {

// Common record prefix used by activity traversal, not an allocation size.
struct __attribute__((may_alias)) ActivityRecordView {
    unsigned unk_00;
    attrib::CollectionHandle attributes;
    unsigned short selector;
    unsigned char unk_1a[0xa];
    ActivityRecordView* next;
};

// Borrowed position and selection mask for the live activity record list.
struct __attribute__((may_alias)) ActivityRecordCursor {
    ActivityRecordView* node;
    unsigned mask;

    // Advance past the current record. The raw reply is the zero-extended
    // matching selector, or the encountered sentinel pointer when exhausted.
    unsigned Advance() volatile;

    // Native TC0 / RET0 boundary, preserving the complete physical EAX reply.
    static unsigned NFS_THISCALL AdvanceNative(ActivityRecordCursor* self)
        __attribute__((noipa, force_align_arg_pointer));
};

static_assert(offsetof(ActivityRecordView, attributes) == 4);
static_assert(offsetof(ActivityRecordView, selector) == 0x18);
static_assert(offsetof(ActivityRecordView, next) == 0x24);
static_assert(sizeof(ActivityRecordCursor) == 8);
static_assert(offsetof(ActivityRecordCursor, mask) == 4);

}  // namespace nfs::race
