#pragma once
#include "game/stl/algorithms/byte_record_sort.h"
#include <cstdint>

namespace nfs::stl {
struct __attribute__((may_alias)) ByteSwapArguments {
    std::uintptr_t volatile first;
    std::uintptr_t volatile second;
    unsigned volatile count;
};
struct __attribute__((may_alias)) ShortRecordRunArguments {
    std::uintptr_t volatile first;
    std::uintptr_t volatile last;
    unsigned volatile width;
    RecordComparison* volatile comparison;
};
#if defined(__i386__)
static_assert(sizeof(ByteSwapArguments) == 12);
static_assert(sizeof(ShortRecordRunArguments) == 16);
#endif

// Byte exchange and small-run selection are shared by the record sorter.
// Borrowed entries retain the caller's live argument cells at the old ABI.
class ByteRecordOperations {
public:
    static void Swap(void* first, void* second, unsigned count);
    static void SortShortRun(void* first, void* last, unsigned width, RecordComparison* comparison);
    static void SwapIncoming(volatile ByteSwapArguments* arguments);
    static void SortIncoming(volatile ShortRecordRunArguments* arguments);
    static void SwapEntry(void*, void*, unsigned);
    static void SortEntry(void*, void*, unsigned, RecordComparison*);
};
}
