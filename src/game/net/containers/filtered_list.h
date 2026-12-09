#pragma once

#include <cstddef>

namespace nfs::net {

// Pool-backed list shared by document, lobby and channel records. The 0x44-byte
// allocation is created here; values remain borrowed.
struct __attribute__((may_alias)) FilteredList {
    union __attribute__((may_alias)) Node {
        Node* nextFree;
        void* value;
    };
    struct __attribute__((may_alias)) Chunk { Chunk* previous; };
    using Filter = int(void* contextA, void* contextB, void* value);

    unsigned growthBase;
    unsigned growthPercent;
    unsigned heavyChanges;
    unsigned lightChanges;
    unsigned freeCount;
    unsigned visibleCount;
    unsigned totalCount;
    void* contextB;
    void* contextA;
    Filter* filter;
    using ValueCompare = int(void* first, void* second, void* left, void* right);
    // Context words are borrowed by the comparator; changing an occupied
    // list marks its partition for rebuilding before publication.
    static FilteredList* SetSort(void* list, void* contextA, void* contextB,
                                ValueCompare* compare) __attribute__((naked));
    static FilteredList* SetFilter(void* list, void* contextA, void* contextB,
                                  Filter* filter) __attribute__((naked));
    static unsigned MarkHeavy(void* list, int raise) __attribute__((naked));
    static FilteredList* RecycleAll(FilteredList* list)
        __attribute__((noipa, force_align_arg_pointer));
    static int CompareLeadingWordDescending(void*, void*, void* left, void* right)
        __attribute__((noipa, force_align_arg_pointer));
    void* sortContextB;
    void* sortContextA;
    ValueCompare* sortCompare;
    unsigned unk_34;
    Node* freeHead;
    Chunk* chunkHead;
    Node** index;

    static FilteredList* Borrow(void* self) { return static_cast<FilteredList*>(self); }
    static const FilteredList* Borrow(const void* self) { return static_cast<const FilteredList*>(self); }
    static unsigned RemoveAt(FilteredList*, int index) __attribute__((noipa));
    static unsigned RemoveNode(FilteredList*, Node* node) __attribute__((noipa));
    static void* ValueAt(const FilteredList*, int index) __attribute__((noipa));
    // Original scalar getters write only EAX; keep ECX/EDX at the raw entries.
    static unsigned __attribute__((naked, noipa)) CountVisible(const FilteredList*);
    static unsigned __attribute__((naked, noipa)) AssociatedWord(const FilteredList*);

    static int CompareIndexNodes(void* context, const void* left, const void* right)
        __attribute__((noipa));

    // The native growth entry receives the list in EBX, with no stack words.
    // Typed callers use GrowSlots; GrowSlotsNative is only the original boundary.
    static int __attribute__((force_align_arg_pointer)) GrowSlots(FilteredList*);
    static int GrowSlotsNative();

    // Cdecl1 at 83E190/836820: raw final free EAX, not a semantic status.
    static unsigned __attribute__((force_align_arg_pointer)) Destroy(FilteredList*);

    // Cdecl entries. Create/Append borrow only their late public argument cells.
    static FilteredList* Create(unsigned seed, unsigned growthBase,
                                unsigned growthPercent);
    static void* Append(FilteredList*, void* value);
    // Optional-list append policy; the complete pointer bits are its int reply.
    static int __attribute__((force_align_arg_pointer))
        AppendIfPresent(FilteredList*, void* value);
    static void __attribute__((noipa, force_align_arg_pointer))
        Replace(FilteredList*, void* node, void* value);
    // 0: unchanged, 1: light mark cleared, 2: partition rebuilt (and sorted if enabled).
    static int __attribute__((noipa, force_align_arg_pointer)) Refresh(FilteredList*);
private:
    static FilteredList* SetSortIncoming(volatile unsigned* cells)
        __attribute__((noipa, force_align_arg_pointer));
    static FilteredList* SetFilterIncoming(volatile unsigned* cells)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned MarkHeavyIncoming(volatile unsigned* cells)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(sizeof(FilteredList::Node) == 4);
static_assert(sizeof(FilteredList) == 0x44);
static_assert(offsetof(FilteredList, heavyChanges) == 8);
static_assert(offsetof(FilteredList, totalCount) == 0x18);
static_assert(offsetof(FilteredList, sortContextB) == 0x28);
static_assert(offsetof(FilteredList, sortContextA) == 0x2c);
static_assert(offsetof(FilteredList, sortCompare) == 0x30);
static_assert(offsetof(FilteredList, filter) == 0x24);
static_assert(offsetof(FilteredList, freeHead) == 0x38);
static_assert(offsetof(FilteredList, chunkHead) == 0x3c);
static_assert(offsetof(FilteredList, index) == 0x40);

} // namespace nfs::net
