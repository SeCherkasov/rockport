#pragma once

#include <cstddef>

namespace nfs::memory {
// Prefix of the shared blocks ordered by their remaining allocation space.
struct RefNode {
    unsigned references;
    unsigned measure;

    void Retain();
    void Release();
    unsigned OrderingKey() const;
};
static_assert(sizeof(RefNode) == 8);
static_assert(offsetof(RefNode, measure) == 4);

struct RefHeapLiftArguments { void* first; int hole; int top; RefNode* value; };
struct RefHeapPopArguments { void* first; void* last; unsigned unused; };
struct RefHeapRangeArguments { void* first; void* last; };
struct RefHeapSwapArguments { void* first; void* second; };
struct RefHeapMedianArguments { void* first; void* middle; void* last; };
struct RefHeapRestoreArguments { void* first; int hole; int count; RefNode* value; };
struct RefHeapExtractArguments { void* first; void* last; void* result; RefNode* value; };

// Slot moves transfer existing references. Only the temporary value copies
// acquire/release references; assigning a slot must not release its old node.
class RefCountedNodeHeap {
public:
    static void Swap(void* first, void* second);
    static void OrderMedian(void* first, void* middle, void* last);
    static void Build(void* first, void* last);
    // Each of these consumes the reference already acquired for value.
    static void Lift(void* first, int hole, int top, RefNode* value);
    static void Restore(void* first, int hole, int count, RefNode* value);
    static void ExtractTo(void* first, void* last, void* result, RefNode* value);
    static void Pop(void* first, void* last, unsigned unused);
    static void Sort(void* first, void* last);

    static void LiftIncoming(const volatile RefHeapLiftArguments* arguments);
    static void BuildIncoming(volatile RefHeapRangeArguments* arguments);
    static void PopIncoming(volatile RefHeapPopArguments* arguments);
    static void SortIncoming(const volatile RefHeapRangeArguments* arguments);
    static void SwapIncoming(const volatile RefHeapSwapArguments* arguments);
    static void OrderMedianIncoming(const volatile RefHeapMedianArguments* arguments);
    static void RestoreIncoming(volatile RefHeapRestoreArguments* arguments);
    static void ExtractToIncoming(volatile RefHeapExtractArguments* arguments);
};
}  // namespace nfs::memory
