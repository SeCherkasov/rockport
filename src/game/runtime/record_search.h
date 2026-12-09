#pragma once

namespace nfs::runtime {

using RecordSearchComparison = int(const void* key, const void* record);
struct __attribute__((may_alias)) RecordSearchArguments {
    const void* key;
    void* records;
    unsigned count;
    unsigned width;
    RecordSearchComparison* compare;
};
#if defined(__i386__)
// The original entry can borrow these arguments from the caller's stack.
static_assert(sizeof(RecordSearchArguments) == 20);
static_assert(__builtin_offsetof(RecordSearchArguments, count) == 8);
static_assert(__builtin_offsetof(RecordSearchArguments, width) == 12);
static_assert(__builtin_offsetof(RecordSearchArguments, compare) == 16);
#endif

class SortedRecordSearch {
public:
    using Compare = RecordSearchComparison;
    static void* Find(const void* key, void* records, unsigned count,
                      unsigned width, Compare* compare);
    static void* FindBorrowed(volatile RecordSearchArguments* arguments);
};

}  // namespace nfs::runtime
