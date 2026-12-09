#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::memory {

// Allocation report columns, witnessed by 64B1A0/64B250. The records follow
// this prefix in the same allocation; its capacity and ownership are unknown.
struct __attribute__((may_alias)) AllocationCategory {
    volatile unsigned level;
    volatile unsigned amount;
    const char* volatile name;
};
static_assert(sizeof(AllocationCategory) == 12);
static_assert(offsetof(AllocationCategory, amount) == 4);
static_assert(offsetof(AllocationCategory, name) == 8);

struct __attribute__((may_alias)) AllocationCategoryTable {
    volatile int count;
    unsigned unk_4;

    __attribute__((noipa, optimize("no-optimize-sibling-calls")))
    int Find(const char* text, unsigned level, int start) const;
    __attribute__((noipa)) int FindIncoming(const char* const volatile& text,
                                           unsigned level, int start) const;
    int FindPath(const char* first, const char* const volatile& second,
                 const char* const volatile& third) const;
    void AddAtPath(const volatile unsigned& amount, const char* first,
                   const char* const volatile& second,
                   const char* const volatile& third);

private:
    AllocationCategory* Record(unsigned index) const;
};
static_assert(sizeof(AllocationCategoryTable) == 8);

} // namespace nfs::memory
