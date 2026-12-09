#pragma once

#include <cstddef>

namespace nfs::containers {

struct __attribute__((may_alias)) RecordInsertArguments32 {
    unsigned where;
    unsigned count;
    unsigned value;
};
static_assert(sizeof(RecordInsertArguments32) == 12);

// Allocator word and three byte pointers for the native eight-word record vector.
struct __attribute__((may_alias)) RecordSequence32 {
    void* allocator;
    unsigned char* first;
    unsigned char* last;
    unsigned char* end;

    unsigned Insert(unsigned char* where, unsigned count, const void* value);
    unsigned Append(const void* value);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
    InsertIncoming(RecordSequence32* receiver,
                   volatile RecordInsertArguments32* arguments);
};

static_assert(sizeof(RecordSequence32) == 16);
static_assert(offsetof(RecordSequence32, first) == 4);
static_assert(offsetof(RecordSequence32, last) == 8);
static_assert(offsetof(RecordSequence32, end) == 12);

}  // namespace nfs::containers
