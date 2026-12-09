#pragma once

#include <cstddef>

namespace nfs::net {

// Borrowed hash table with string or integer keys. String keys are not copied.
struct __attribute__((may_alias)) NetworkNameTable {
    struct __attribute__((may_alias)) Node {
        Node* volatile next;
        volatile unsigned value;
        const char* volatile name;
    };
    struct __attribute__((may_alias)) IntegerNode {
        IntegerNode* volatile next;
        volatile unsigned value;
        volatile int key;
    };
    using Comparator = int(const char* candidate, const char* wanted);

    volatile unsigned liveCount;
    volatile int popCursor;
    volatile int walkCursor;
    Node* volatile iteratorNode;
    volatile int modulus;
    Node* volatile* volatile buckets;
    Node* volatile blocks;
    Node* volatile freeList;
    Comparator* volatile compare;

    static NetworkNameTable* Borrow(void* table) {
        return static_cast<NetworkNameTable*>(table);
    }
    static const NetworkNameTable* Borrow(const void* table) {
        return static_cast<const NetworkNameTable*>(table);
    }

    static int __attribute__((noipa, force_align_arg_pointer))
    NameBucket(const NetworkNameTable*, const char* name);
    // Original boundary: name in EDX, table in stack word 1; plain RET.
    static int __attribute__((naked, noipa)) NameBucketNative(const NetworkNameTable*);
    static void* FindName(const NetworkNameTable*, const char* name) __attribute__((noipa));
    static void* RemoveName(NetworkNameTable*, const char* name) __attribute__((noipa));
    static void* __attribute__((naked, noipa))
    ReplaceName(NetworkNameTable*, const char* name, void* value);

    static NetworkNameTable* Create(int records, int buckets) __attribute__((noipa));
    static int __attribute__((naked, noipa)) Grow(NetworkNameTable*, int count);
    static int Clear(NetworkNameTable* table) __attribute__((noipa));
    static void Destroy(NetworkNameTable* table) __attribute__((noipa));
    static unsigned PopAny(NetworkNameTable* table) __attribute__((noipa));
    static NetworkNameTable* Rewind(NetworkNameTable* table) __attribute__((noipa));
    static unsigned __attribute__((naked, noipa))
    Next(NetworkNameTable*, int* key);
    static unsigned __attribute__((naked, noipa))
    ReplaceInteger(NetworkNameTable*, int key, unsigned value);

    // Integer-keyed lookup: returns the full stored word as a borrowed pointer.
    static void* FindInteger(const NetworkNameTable* table, int key)
        __attribute__((noipa));

    static int __attribute__((naked, noipa))
    InsertInteger(NetworkNameTable*, int key, unsigned value);
    static unsigned RemoveInteger(NetworkNameTable* table, int key)
        __attribute__((noipa));

    // Inserts at the bucket head. Returns 1 on insertion or -1 on failed growth.
    static int __attribute__((naked, noipa))
    Insert(NetworkNameTable*, const char* name, unsigned value);

private:
    static void* __attribute__((noipa, force_align_arg_pointer))
    ReplaceNameBorrowed(const volatile unsigned* cells);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
    NextBorrowed(const volatile unsigned* cells);
    static int __attribute__((noipa, force_align_arg_pointer))
    GrowBorrowed(const volatile unsigned* cells);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
    ReplaceIntegerBorrowed(const volatile unsigned* cells);

    // NEG/CDQ/IDIV, including INT_MIN and hardware division faults.
    static int IntegerBucket(const NetworkNameTable* table, int key) {
        int magnitude = key;
        int slot;
        asm volatile(
            "testl %%eax, %%eax\n\t"
            "jns 1f\n\t"
            "negl %%eax\n\t"
            "1: cdq\n\t"
            "idivl %[modulus]"
            : "+&a"(magnitude), "=&d"(slot)
            : [modulus] "rm"(table->modulus)
            : "cc");
        return slot;
    }

    static int __attribute__((noipa, force_align_arg_pointer))
    InsertIntegerBorrowed(const volatile unsigned* cells);

    static int __attribute__((noipa, force_align_arg_pointer))
    InsertBorrowed(const volatile unsigned* cells);
};

static_assert(sizeof(NetworkNameTable::Node) == 0x0c &&
    offsetof(NetworkNameTable::Node, value) == 0x04 &&
    offsetof(NetworkNameTable::Node, name) == 0x08);
static_assert(sizeof(NetworkNameTable::IntegerNode) == 0x0c &&
    offsetof(NetworkNameTable::IntegerNode, value) == 0x04 &&
    offsetof(NetworkNameTable::IntegerNode, key) == 0x08);
static_assert(sizeof(NetworkNameTable) == 0x24 &&
    offsetof(NetworkNameTable, popCursor) == 0x04 &&
    offsetof(NetworkNameTable, walkCursor) == 0x08 &&
    offsetof(NetworkNameTable, blocks) == 0x18 &&
    offsetof(NetworkNameTable, iteratorNode) == 0x0c &&
    offsetof(NetworkNameTable, modulus) == 0x10 &&
    offsetof(NetworkNameTable, buckets) == 0x14 &&
    offsetof(NetworkNameTable, freeList) == 0x1c &&
    offsetof(NetworkNameTable, compare) == 0x20);

class NetworkNameLookup final {
public:
    // Resolves a name in the owner's record table and returns the borrowed
    // record. A missing table, name, or entry yields null.
    static void* FindRecord(const void* directory, const char* name)
        __attribute__((noipa));
};

}  // namespace nfs::net
