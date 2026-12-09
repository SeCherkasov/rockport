#include "game/memory/allocation/category_table.h"
#include "game/string/string.h"
#include "core/hook.h"
#include <bit>

namespace nfs::memory {
AllocationCategory* AllocationCategoryTable::Record(unsigned index) const {
    return reinterpret_cast<AllocationCategory*>(
        reinterpret_cast<unsigned>(this) + 8u + index * 12u);
}

int AllocationCategoryTable::FindIncoming(const char* const volatile& text,
                                         unsigned level, int start) const {
    unsigned index = static_cast<unsigned>(start) + 1u;
    AllocationCategory* record = Record(index);
    while (std::bit_cast<int>(index) < count) {
        if (record->level == level && str::Compare(record->name, text) == 0)
            return std::bit_cast<int>(index);
        ++index;
        record = reinterpret_cast<AllocationCategory*>(
            reinterpret_cast<unsigned>(record) + 12u);
    }
    return -1;
}

int AllocationCategoryTable::Find(const char* text, unsigned level, int start) const {
    return FindIncoming(text, level, start);
}

int AllocationCategoryTable::FindPath(const char* first,
                                     const char* const volatile& second,
                                     const char* const volatile& third) const {
    int index = Find(first, 0, -1);
    if (index < 0) return index;
    const char* const secondName = second;
    if (secondName == nullptr) return index;
    index = Find(secondName, 1, index);
    if (index < 0) return index;
    const char* const thirdName = third;
    return thirdName == nullptr ? index : Find(thirdName, 2, index);
}

void AllocationCategoryTable::AddAtPath(const volatile unsigned& amount,
                                       const char* first,
                                       const char* const volatile& second,
                                       const char* const volatile& third) {
    const int index = FindPath(first, second, third);
    if (index >= 0) {
        // Native reads the incoming amount after all comparisons. Both the
        // addition and the record address use wrapping 32-bit arithmetic.
        const unsigned increment = amount;
        AllocationCategory& record = *Record(static_cast<unsigned>(index));
        record.amount = record.amount + increment;
    }
}

namespace {
__attribute__((noipa, optimize("no-optimize-sibling-calls")))
int NFS_THISCALL FindCategory(AllocationCategoryTable* self, const char* text,
                             unsigned level, int start) {
    return self->FindIncoming(text, level, start);
}
// The last nested search owns a separate outgoing packet in the original.
// A tail call would overwrite this entry's still-observable incoming words.
__attribute__((noipa, optimize("no-optimize-sibling-calls")))
int NFS_THISCALL FindCategoryPath(AllocationCategoryTable* self, const char* first,
                                 const char* second, const char* third) {
    return self->FindPath(first, second, third);
}
__attribute__((noipa))
void NFS_THISCALL AddCategoryPath(AllocationCategoryTable* self, unsigned amount,
                                 const char* first, const char* second,
                                 const char* third) {
    self->AddAtPath(amount, first, second, third);
}
}
} // namespace nfs::memory

NFS_BIND_CODE(0x0064b1a0, nfs::memory::FindCategory);
NFS_DIAGNOSTIC_CODE(0x0064b1a0, nfs::memory::FindCategory);
NFS_BIND_CODE(0x0064b200, nfs::memory::FindCategoryPath);
NFS_DIAGNOSTIC_CODE(0x0064b200, nfs::memory::FindCategoryPath);
NFS_BIND_CODE(0x0064b250, nfs::memory::AddCategoryPath);
NFS_DIAGNOSTIC_CODE(0x0064b250, nfs::memory::AddCategoryPath);
