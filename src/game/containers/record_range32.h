#pragma once

#include <cstdint>
#include <cstddef>
#include "core/original.h"

namespace nfs::containers {
struct __attribute__((may_alias)) RawRecord32 {
    unsigned volatile words[8];
};
static_assert(sizeof(RawRecord32) == 32);
struct __attribute__((may_alias)) RecordRange32Arguments {
    std::uintptr_t volatile first;
    std::uintptr_t volatile middle;
    std::uintptr_t volatile last;
};
static_assert(sizeof(RecordRange32Arguments) == 3*sizeof(std::uintptr_t));

struct __attribute__((may_alias)) RecordPartition32 {
    std::uintptr_t volatile first;
    std::uintptr_t volatile last;
};
static_assert(sizeof(RecordPartition32) == 2*sizeof(std::uintptr_t));
static_assert(offsetof(RecordPartition32, last) == sizeof(std::uintptr_t));
struct __attribute__((may_alias)) RecordPartition32Arguments {
    std::uintptr_t volatile result;
    std::uintptr_t volatile first;
    std::uintptr_t volatile last;
};
static_assert(sizeof(RecordPartition32Arguments) == 3*sizeof(std::uintptr_t));
static_assert(offsetof(RecordPartition32Arguments, first) == sizeof(std::uintptr_t));
static_assert(offsetof(RecordPartition32Arguments, last) == 2*sizeof(std::uintptr_t));

struct __attribute__((may_alias)) RecordHeap32Arguments {
    std::uintptr_t volatile first;
    int volatile hole;
    int volatile limit;
    RawRecord32 value;
};
static_assert(sizeof(RecordHeap32Arguments) == sizeof(std::uintptr_t)+40);
static_assert(offsetof(RecordHeap32Arguments, value) == sizeof(std::uintptr_t)+8);
struct __attribute__((may_alias)) RecordHeapRange32Arguments {
    std::uintptr_t volatile first;
    std::uintptr_t volatile last;
};
static_assert(sizeof(RecordHeapRange32Arguments) == 2*sizeof(std::uintptr_t));

struct __attribute__((may_alias)) RecordSort32Arguments {
    std::uintptr_t volatile first;
    std::uintptr_t volatile last;
    int volatile ideal;
};
static_assert(sizeof(RecordSort32Arguments) == 3*sizeof(std::uintptr_t));
static_assert(offsetof(RecordSort32Arguments, ideal) == 2*sizeof(std::uintptr_t));

class RecordRange32 {
public:
    // Three complete forward word transfers, including partially overlapping records.
    static RawRecord32* Exchange(RawRecord32* left, RawRecord32* right);
    static void OrderThree(RawRecord32* first, RawRecord32* second, RawRecord32* third);
    static void Rotate(RawRecord32* first, RawRecord32* middle, RawRecord32* last);
    static void SamplePivot(RawRecord32* first, RawRecord32* middle, RawRecord32* last);
    static void InsertionSort(RawRecord32* first, RawRecord32* last);
    static void SiftUp(RawRecord32* first, int hole, int top, const RawRecord32& value);
    static void AdjustHeap(RawRecord32* first, int hole, int limit, const RawRecord32& value);
    static void MakeHeap(RawRecord32* first, RawRecord32* last);
    static void PopHeap(RawRecord32* first, RawRecord32* last);
    static void SortHeap(RawRecord32* first, RawRecord32* last);
    static void Sort(RawRecord32* first, RawRecord32* last, int ideal);
    static RecordPartition32* Partition(RecordPartition32* result,
        RawRecord32* first, RawRecord32* last);
private:
    friend struct RecordRange32Entries;
    static void SortIncoming(volatile RecordSort32Arguments* incoming);
    static void SiftUpIncoming(volatile RecordHeap32Arguments* incoming);
    static void AdjustHeapIncoming(volatile RecordHeap32Arguments* incoming);
    static void MakeHeapIncoming(volatile RecordHeapRange32Arguments* incoming);
    static void OrderThreeIncoming(volatile RecordRange32Arguments* arguments);
    static void RotateIncoming(volatile RecordRange32Arguments* arguments);
    static void SamplePivotIncoming(volatile RecordRange32Arguments* arguments);
    static RecordPartition32* PartitionIncoming(volatile RecordPartition32Arguments* arguments);
};
struct RecordRange32Entries {
    template <unsigned Identity>
    static RawRecord32* Exchange(void* left, void* right)
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static void Sort(void* first, void* last, int ideal);
    static unsigned SortAll(void* first, void* last);
    static void SiftUp(void* first, int hole, int top, RawRecord32 value);
    static void AdjustHeap(void* first, int hole, int limit, RawRecord32 value);
    static void MakeHeap(void* first, void* last);
    static void OrderThree(void* first, void* second, void* third);
    static void Rotate(void* first, void* middle, void* last);
    static void SamplePivot(void* first, void* middle, void* last);
    static RecordPartition32* Partition(void* result, void* first, void* last);
};
}  // namespace nfs::containers
