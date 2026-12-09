#include "game/containers/natural_run_sort.h"
#include "game/net/containers/filtered_list.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include <bit>

namespace nfs::net {
void* Alloc_78af00(unsigned size);
namespace {
using Node = FilteredList::Node;

// Index arithmetic is x86 word arithmetic, including wrapped limits and SAR counts.
// Each slot holds a borrowed node; the extra half of the index is partition scratch.
struct __attribute__((may_alias)) IndexSlot { Node* node; };
struct IndexCursor {
    unsigned address;
    explicit IndexCursor(Node** base) : address(reinterpret_cast<unsigned>(base)) {}
    Node* Read() const {
        return reinterpret_cast<const volatile IndexSlot*>(address)->node;
    }
    void Write(Node* node) const {
        reinterpret_cast<volatile IndexSlot*>(address)->node = node;
    }
    void Advance() { address += 4u; }
    IndexCursor After(unsigned count) const {
        IndexCursor end = *this;
        end.address += count * 4u;
        return end;
    }
    unsigned CountFrom(Node** base) const {
        const unsigned distance = address - reinterpret_cast<unsigned>(base);
        return static_cast<unsigned>(std::bit_cast<int>(distance) >> 2);
    }
};

void MarkVisibleChange(volatile FilteredList* list) {
    list->heavyChanges = list->heavyChanges + 1u;
}

struct Partition {
    IndexCursor kept;
    IndexCursor dropped;
};
Partition PartitionVisible(volatile FilteredList* list) {
    const unsigned initialCount = list->totalCount;
    Node** const initialBase = list->index;
    IndexCursor cursor(initialBase);
    Partition result{cursor, cursor.After(initialCount)};
    unsigned limit = result.dropped.address;
    while (cursor.address != limit) {
        FilteredList::Filter* const filter = list->filter;
        bool visible = true;
        if (filter != nullptr) {
            Node* const node = cursor.Read();
            void* const value = static_cast<volatile Node*>(node)->value;
            void* const contextB = list->contextB;
            void* const contextA = list->contextA;
            visible = filter(contextA, contextB, value) > 0;
        }
        // The filter can replace the slot as well as the list's limit.
        Node* const freshNode = cursor.Read();
        if (visible) {
            result.kept.Write(freshNode);
            result.kept.Advance();
        } else {
            result.dropped.Write(freshNode);
            result.dropped.Advance();
        }
        const unsigned freshCount = list->totalCount;
        Node** const freshBase = list->index;
        cursor.Advance();
        limit = IndexCursor(freshBase).After(freshCount).address;
    }
    return result;
}

void PublishPartition(volatile FilteredList* list, Partition& partition) {
    Node** const base = list->index;
    const unsigned count = list->totalCount;
    const unsigned visible = partition.kept.CountFrom(base);
    IndexCursor tail = IndexCursor(base).After(count);
    list->visibleCount = visible;
    while (tail.address != partition.dropped.address) {
        partition.kept.Write(tail.Read());
        tail.Advance();
        partition.kept.Advance();
    }
}

void PublishCountAndSort(FilteredList* self, const Partition& partition) {
    auto* const list = static_cast<volatile FilteredList*>(self);
    Node** const base = list->index;
    FilteredList::ValueCompare* const compare = list->sortCompare;
    list->totalCount = partition.kept.CountFrom(base);
    if (compare != nullptr) {
        const unsigned visible = list->visibleCount;
        ::nfs::containers::NaturalRunSort::Sort(
            self, base, std::bit_cast<int>(visible), 4, &FilteredList::CompareIndexNodes);
    }
}
} // namespace

extern "C" FilteredList* __attribute__((noipa, force_align_arg_pointer))
FilteredListCreate(const volatile unsigned* arguments) {
    auto* const self = static_cast<FilteredList*>(Alloc_78af00(0x44u));
    ::nfs::ZeroWordsBlock(self, 0x11u);
    auto* const list = static_cast<volatile FilteredList*>(self);
    list->growthBase = arguments[0];
    FilteredList::GrowSlots(self);
    // Hold both late words before publication, even if the allocation aliases them.
    const unsigned base = arguments[1];
    const unsigned percent = arguments[2];
    list->growthBase = base;
    list->growthPercent = percent;
    return self;
}

extern "C" void* __attribute__((noipa, force_align_arg_pointer))
FilteredListAppend(FilteredList* self, void* const volatile* valueCell) {
    auto* const list = static_cast<volatile FilteredList*>(self);
    if (list->freeHead == nullptr && FilteredList::GrowSlots(self) < 1)
        return nullptr;
    // The public S8 cell is read only after successful growth.
    void* const value = *valueCell;
    Node* const node = list->freeHead;
    list->freeHead = static_cast<volatile Node*>(node)->nextFree;
    static_cast<volatile Node*>(node)->value = value;
    const unsigned index = list->totalCount;
    Node** const base = list->index;
    IndexCursor(base).After(index).Write(node);
    const unsigned count = list->totalCount;
    const unsigned free = list->freeCount;
    list->totalCount = count + 1u;
    FilteredList::Filter* const filter = list->filter;
    list->freeCount = free - 1u;
    bool visible = true;
    if (filter != nullptr) {
        void* const freshValue = static_cast<volatile Node*>(node)->value;
        void* const contextB = list->contextB;
        void* const contextA = list->contextA;
        visible = filter(contextA, contextB, freshValue) > 0;
    }
    if (visible)
        MarkVisibleChange(list);
    return node;
}

void FilteredList::Replace(FilteredList* self, void* entry, void* value) {
    auto* const list = static_cast<volatile FilteredList*>(self);
    auto* const node = static_cast<volatile Node*>(entry);
    Filter* const initialFilter = list->filter;
    bool changed = true;
    if (initialFilter != nullptr) {
        void* const oldValue = node->value;
        if (oldValue != value) {
            void* const contextA = list->contextA;
            void* const contextB = list->contextB;
            if (initialFilter(contextA, contextB, oldValue) <= 0) {
                void* const freshB = list->contextB;
                void* const freshA = list->contextA;
                Filter* const freshFilter = list->filter;
                changed = freshFilter(freshA, freshB, value) > 0;
            }
        }
    }
    if (changed)
        MarkVisibleChange(list);
    node->value = value;
}

int FilteredList::Refresh(FilteredList* self) {
    auto* const list = static_cast<volatile FilteredList*>(self);
    const unsigned heavy = list->heavyChanges;
    const unsigned light = list->lightChanges;
    if (heavy + light == 0)
        return 0;
    if (heavy == 0) {
        list->lightChanges = 0;
        return 1;
    }
    Partition partition = PartitionVisible(list);
    PublishPartition(list, partition);
    PublishCountAndSort(self, partition);
    list->heavyChanges = 0;
    list->lightChanges = 0;
    return 2;
}
FilteredList* FilteredList::SetSortIncoming(volatile unsigned* cells) {
    auto* const self = reinterpret_cast<FilteredList*>(cells[0]);
    auto* const list = static_cast<volatile FilteredList*>(self);
    const unsigned total = list->totalCount;
    if (std::bit_cast<int>(total) > 0) list->heavyChanges = 1;
    const unsigned first = cells[1];
    const unsigned second = cells[2];
    list->sortContextA = reinterpret_cast<void*>(first);
    const unsigned compare = cells[3];
    list->sortContextB = reinterpret_cast<void*>(second);
    list->sortCompare = reinterpret_cast<ValueCompare*>(compare);
    return self;
}

FilteredList* FilteredList::SetSort(void*, void*, void*, ValueCompare*) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 4(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&SetSortIncoming) : "eax", "ecx", "edx", "memory", "cc");
}

int FilteredList::CompareLeadingWordDescending(void*, void*, void* left, void* right) {
    const unsigned b = *static_cast<const volatile unsigned*>(right);
    const unsigned a = *static_cast<const volatile unsigned*>(left);
    return std::bit_cast<int>(b - a);
}

FilteredList* FilteredList::SetFilterIncoming(volatile unsigned* cells) {
    auto* const self = reinterpret_cast<FilteredList*>(cells[0]);
    auto* const list = static_cast<volatile FilteredList*>(self);
    const unsigned total = list->totalCount;
    if (std::bit_cast<int>(total) > 0) list->heavyChanges = 1;
    const unsigned first = cells[1];
    const unsigned second = cells[2];
    list->contextA = reinterpret_cast<void*>(first);
    const unsigned filter = cells[3];
    list->contextB = reinterpret_cast<void*>(second);
    list->filter = reinterpret_cast<Filter*>(filter);
    return self;
}

FilteredList* FilteredList::SetFilter(void*, void*, void*, Filter*) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 4(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&SetFilterIncoming) : "eax", "ecx", "edx", "memory", "cc");
}

unsigned FilteredList::MarkHeavyIncoming(volatile unsigned* cells) {
    const unsigned raise = cells[1];
    auto* const list = reinterpret_cast<volatile FilteredList*>(cells[0]);
    if (raise != 0) list->heavyChanges = list->heavyChanges + 1u;
    const unsigned heavy = list->heavyChanges;
    return std::bit_cast<int>(heavy) > 0 ? 1u : 0u;
}

unsigned FilteredList::MarkHeavy(void*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 4(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&MarkHeavyIncoming) : "eax", "ecx", "edx", "memory", "cc");
}

FilteredList* FilteredList::RecycleAll(FilteredList* self) {
    auto* const list = static_cast<volatile FilteredList*>(self);
    unsigned count = list->totalCount;
    unsigned index = 0;
    while (std::bit_cast<int>(index) < std::bit_cast<int>(count)) {
        Node** const base = list->index;
        Node* const node = *reinterpret_cast<Node* volatile*>(base + index);
        Node* const head = list->freeHead;
        static_cast<volatile Node*>(node)->nextFree = head;
        list->freeHead = node;
        count = list->totalCount;
        ++index;
    }
    const unsigned total = list->totalCount;
    list->freeCount = list->freeCount + total;
    list->visibleCount = 0;
    list->totalCount = 0;
    list->heavyChanges = 1;
    return self;
}

// 0x00836830. Missing list is refused before calling the existing append.
int FilteredList::AppendIfPresent(FilteredList* list, void* value) {
    if (list == nullptr) {
        return 0;
    }
    return reinterpret_cast<int>(FilteredList::Append(list, value));
}

} // namespace nfs::net

NFS_BIND_CODE(0x0083e290, nfs::net::FilteredList::Replace);
NFS_DIAGNOSTIC_CODE(0x0083e290, nfs::net::FilteredList::Replace);
NFS_BIND_CODE(0x0083e480, nfs::net::FilteredList::Refresh);
NFS_DIAGNOSTIC_CODE(0x0083e480, nfs::net::FilteredList::Refresh);

NFS_BIND_CODE(0x00836830, nfs::net::FilteredList::AppendIfPresent);
NFS_DIAGNOSTIC_CODE(0x00836830, nfs::net::FilteredList::AppendIfPresent);
NFS_BIND_CODE(0x0083e3e0, nfs::net::FilteredList::SetSort);
NFS_DIAGNOSTIC_CODE(0x0083e3e0, nfs::net::FilteredList::SetSort);
NFS_BIND_CODE(0x0078b8b0, nfs::net::FilteredList::CompareLeadingWordDescending);
NFS_DIAGNOSTIC_CODE(0x0078b8b0, nfs::net::FilteredList::CompareLeadingWordDescending);
NFS_BIND_CODE(0x0083e410, nfs::net::FilteredList::SetFilter);
NFS_DIAGNOSTIC_CODE(0x0083e410, nfs::net::FilteredList::SetFilter);
NFS_BIND_CODE(0x0083e440, nfs::net::FilteredList::MarkHeavy);
NFS_DIAGNOSTIC_CODE(0x0083e440, nfs::net::FilteredList::MarkHeavy);
NFS_BIND_CODE(0x0083e1d0, nfs::net::FilteredList::RecycleAll);
NFS_DIAGNOSTIC_CODE(0x0083e1d0, nfs::net::FilteredList::RecycleAll);
