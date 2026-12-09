#pragma once
#include <cstddef>

namespace nfs::stl {
using RecordComparison = int(const void*, const void*);

// A borrowed view of the native four arguments. Comparators can change the
// live width or comparator cell; the execution reads them where native does.
struct __attribute__((may_alias)) RecordSortArguments {
    void* volatile base;
    unsigned volatile count;
    unsigned volatile width;
    RecordComparison* volatile comparison;
};
#if defined(__i386__)
static_assert(sizeof(RecordSortArguments) == 16);
static_assert(offsetof(RecordSortArguments, width) == 8);
static_assert(offsetof(RecordSortArguments, comparison) == 12);
#endif

class ByteRecordSort {
public:
    static void Sort(void* base, unsigned count, unsigned width, RecordComparison* comparison);
    static void SortBorrowed(const volatile RecordSortArguments* arguments);
    static void RunBorrowed(const volatile RecordSortArguments* arguments);
    static void NativeEntry(void*, unsigned, unsigned, const void*);
};
}
