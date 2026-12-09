#include "game/net/containers/filtered_list.h"
#include "game/net/containers/network_name_lookup.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "platform/win32/collidewatch.h"

namespace nfs::b17 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

inline const char* Bytes(const void* self, unsigned offset) {
    return reinterpret_cast<const char*>(self) + offset;
}

}  // namespace

}  // namespace nfs::b17


namespace nfs::math {

// ========================================================== math ====

using nfs::b17::At;
using nfs::b17::Bytes;

}  // namespace nfs::math

namespace nfs::stl {

// =========================================================== stl ====

using nfs::b17::At;
using nfs::b17::Bytes;

}  // namespace nfs::stl

namespace nfs::net {

// ======================================================= unknown ====

using nfs::b17::At;
using nfs::b17::Bytes;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;
using nfs::b17::Bytes;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;
using nfs::b17::Bytes;

using nfs::b17::At;
using nfs::b17::Bytes;

using nfs::b17::At;

using nfs::b17::At;
using nfs::b17::Bytes;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

// 0x00838160. One dword of flags, reached through a pointer at the object's
// +0x00 and read at +0xF8. The answer is one only when three separate groups
// are all clear: bits 18 and 19, bit 2, and bit 9.
//
// The original spells that out as two booleans joined with `or` and then
// inverted -- and along the way it parks a scratch value in the caller's
// argument slot (`mov DWORD PTR [esp+0x8],esi`). That store is not reproduced:
// MSVC treats the outgoing-argument area as clobbered by any call, so no
// caller can be reading the slot back.
int IsClear_838160(const void* owner) {
    const void* const inner = nfs::b17::At<const void*>(owner, 0);
    const unsigned flags = nfs::b17::At<unsigned>(inner, 0xf8);
    return (flags & 0x000c0204u) == 0u ? 1 : 0;
}

// 0x0083E2F0, 8 callers. Take the entry at `index` out of the pointer array
// at self+0x40, whose length is self+0x18, and put the slot itself on the
// free list headed at self+0x38.
//
// An index below self+0x14 also moves that boundary: the counter at self+8
// goes up by one and the boundary down by one. The answer is the slot's
// leading word as it stood before the free-list link went in.
unsigned FilteredList::RemoveAt(FilteredList* self, int index) {
    volatile FilteredList* const list = self;
    const int count = static_cast<int>(list->totalCount);
    if (index >= count) return 0u;
    Node* volatile* const slots = list->index;
    volatile Node* const node = slots[index];
    if (node == nullptr) return 0u;
    const int boundary = static_cast<int>(list->visibleCount);
    if (index < boundary) {
        list->heavyChanges = list->heavyChanges + 1u;
        list->visibleCount = static_cast<unsigned>(boundary) - 1u;
    }
    list->totalCount = static_cast<unsigned>(count) - 1u;
    for (int at = index; at < static_cast<int>(list->totalCount); ++at) {
        Node* volatile* const array = list->index;
        Node* const next = array[at + 1];
        array[at] = next;
    }
    const unsigned previous = reinterpret_cast<unsigned>(node->value);
    node->nextFree = list->freeHead;
    const unsigned freeCount = list->freeCount;
    list->freeHead = const_cast<Node*>(node);
    list->freeCount = freeCount + 1u;
    return previous;
}


// 0x0083E3A0, 5 callers, eight bytes. cdecl, plain `ret`.
//
// The naked typed entry preserves the original EAX-only register effect.
unsigned FilteredList::CountVisible([[maybe_unused]] const FilteredList* list) {
    asm volatile("mov 4(%%esp),%%eax\n\tmov 0x14(%%eax),%%eax\n\tret" ::: "memory");
}

// 0x00852D60. The bucket a string belongs to: hash it, drop the sign bit and
// take the remainder by the table's own modulus at +0x10.
//
// Two things about the hash. The character test is SIGNED -- `cmp cl,0x20`
// followed by `jle` -- so everything at or below a space is skipped and so is
// every byte with the high bit set. And the byte is folded with 0x5F before it
// is added, which is what makes the hash case-insensitive over letters.
//
// NameBucket has a typed cdecl interface; the raw EDX entry stays below.
int NetworkNameTable::NameBucket(const NetworkNameTable* table, const char* text) {
    unsigned hash = 0u;
    for (const char* cursor = text; *cursor != '\0'; ++cursor) {
        if (static_cast<signed char>(*cursor) > 0x20) {
            hash = hash * 0x83u + (static_cast<unsigned char>(*cursor) & 0x5fu);
        }
    }
    return static_cast<int>(hash & 0x7fffffffu) % table->modulus;
}
int NetworkNameTable::NameBucketNative([[maybe_unused]] const NetworkNameTable* table) {
    asm volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "mov %%eax,%%edx\n\tmov 4(%%esp),%%ecx\n\tret"
        :: [body] "i" (&NetworkNameTable::NameBucket) : "memory", "cc");
}


// 0x00853010. Take the record with this key out of a chained hash table and
// answer with its +0x04; zero when there is none.
//
// The bucket is the remainder of |key| divided by the modulus at +0x10, and it
// is a SIGNED division: `neg eax` on the one key it cannot negate, 0x80000000,
// leaves the value negative, `cdq` sign-extends it, and `idiv` answers with a
// remainder below zero. `lea ecx,[eax+edx*4]` then takes a slot underneath the
// bucket array. Doing this unsigned agrees on every other key and is off by
// twice the remainder on that one.
//
// The order at the end is the original's: the chain is relinked, then the head
// cursor at +0x0C is fixed if it pointed at this record, then the record goes
// on the free list at +0x1C and only after that is +0x04 read out of it. The
// record's own next pointer is overwritten on the way, so the read of the free
// list head has to come after both uses of it.
unsigned NetworkNameTable::RemoveInteger(NetworkNameTable* table, int key) {
    const int bucket = IntegerBucket(table, key);
    auto* slot = reinterpret_cast<IntegerNode* volatile*>(table->buckets) + bucket;
    IntegerNode* node = *slot;
    while (node != nullptr) {
        IntegerNode* const candidate = *slot;
        if (candidate->key == key) {
            IntegerNode* const next = node->next;
            *slot = next;
            if (table->iteratorNode == reinterpret_cast<Node*>(node)) {
                table->iteratorNode = reinterpret_cast<Node*>(node->next);
            }
            node->next = reinterpret_cast<IntegerNode*>(table->freeList);
            const unsigned count = table->liveCount - 1u;
            table->freeList = reinterpret_cast<Node*>(node);
            table->liveCount = count;
            return node->value;
        }
        slot = &candidate->next;
        node = *slot;
    }
    return 0u;
}


}  // namespace nfs::net

NFS_BIND_CODE(0x00838160, nfs::net::IsClear_838160);
NFS_DIAGNOSTIC_CODE(0x00838160, nfs::net::IsClear_838160);
NFS_BIND_CODE(0x0083e2f0, nfs::net::FilteredList::RemoveAt);
NFS_DIAGNOSTIC_CODE(0x0083e2f0, nfs::net::FilteredList::RemoveAt);
NFS_BIND_CODE(0x0083e3a0, nfs::net::FilteredList::CountVisible);
NFS_DIAGNOSTIC_CODE(0x0083e3a0, nfs::net::FilteredList::CountVisible);
NFS_BIND_CODE(0x00852d60, nfs::net::NetworkNameTable::NameBucketNative);
NFS_DIAGNOSTIC_CODE(0x00852d60, nfs::net::NetworkNameTable::NameBucketNative);
NFS_BIND_CODE(0x00853010, nfs::net::NetworkNameTable::RemoveInteger);
NFS_DIAGNOSTIC_CODE(0x00853010, nfs::net::NetworkNameTable::RemoveInteger);
