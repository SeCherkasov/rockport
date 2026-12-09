#include "game/lua/tables/table_key_lookup.h"
#include "game/lua/tables/table_insertion.h"
#include "game/lua/tables/table_resizing.h"
#include "game/lua/memory/block_allocator.h"
#include "game/lua/memory/object_size_encoding.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
void RunError_613880(void* state, const char* format, ...);

namespace {
struct __attribute__((may_alias)) ResizeNode {
    Value key;
    Value value;
    ResizeNode* next;
};
static_assert(offsetof(ResizeNode, value) == 8);
static_assert(offsetof(ResizeNode, next) == 0x10);
static_assert(sizeof(ResizeNode) == 0x14);

template<class T> volatile T& Field(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
unsigned Word(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile unsigned*>(
        static_cast<const unsigned char*>(base) + offset);
}
void* Offset(void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}
Value* NilObject() {
    return reinterpret_cast<Value*>(NFS_AT(rdata_008A3C00, 0x5c));
}

struct ArrayAllocation {
    ValueStack* const volatile* stateCell;
    void* block;
    unsigned was;
    unsigned wanted;
};
static_assert(offsetof(ArrayAllocation, block) == 4);
static_assert(offsetof(ArrayAllocation, was) == 8);
static_assert(offsetof(ArrayAllocation, wanted) == 12);

// 607B66..607B7A: read the actual state while kind/size are pending.
__attribute__((naked, noipa)) void* NFS_STDCALL AllocateArray(const ArrayAllocation*) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi,-8\n\t"
        "movl 8(%%esp),%%esi\n\tpushl $6\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl (%%esi),%%eax\n\tmovl (%%eax),%%edx\n\t"
        "pushl 8(%%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 4(%%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[resize]\n\t"
        "addl $20,%%esp\n\t.cfi_adjust_cfa_offset -20\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret $4"
        : : [resize] "i"(&BlockAllocator::Resize) : "memory");
}

struct ShrinkAllocation {
    ValueStack* state;
    TableStorage* table;
    unsigned was;
    unsigned wanted;
};
static_assert(offsetof(ShrinkAllocation, table) == 4);
static_assert(offsetof(ShrinkAllocation, was) == 8);
static_assert(offsetof(ShrinkAllocation, wanted) == 12);
// 60BB44..60BB54: the array pointer is read after two pending words.
__attribute__((naked, noipa)) void* NFS_STDCALL ShrinkArray(const ShrinkAllocation*) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi,-8\n\t"
        "movl 8(%%esp),%%esi\n\tpushl $6\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl 4(%%esi),%%eax\n\tmovl 12(%%eax),%%edx\n\t"
        "pushl 8(%%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl (%%esi)\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[resize]\n\t"
        "addl $20,%%esp\n\t.cfi_adjust_cfa_offset -20\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret $4"
        : : [resize] "i"(&BlockAllocator::Resize) : "memory");
}

// Existing lookup boundary: key in ESI, table as one cdecl word.
__attribute__((naked, noipa)) Value* NFS_STDCALL FindAny(TableStorage*, const ResizeNode*) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi,-8\n\t"
        "movl 12(%%esp),%%esi\n\tpushl 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(6323264) "\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret $8"
        : : : "memory");
}
struct NumberInsertion {
    const TableResizeArguments* arguments;
    TableStorage* table;
    int index;
    Value key;
};
static_assert(offsetof(NumberInsertion, table) == 4);
static_assert(offsetof(NumberInsertion, index) == 8);
static_assert(offsetof(NumberInsertion, key) == 12);
// 60BAF4..60BB0F: FILD, late state, two pending words, single FSTP32.
__attribute__((naked, noipa)) Value* NFS_STDCALL InsertNumber(NumberInsertion*) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi,-8\n\t"
        "movl 8(%%esp),%%esi\n\tfildl 8(%%esi)\n\t"
        "movl (%%esi),%%eax\n\tmovl (%%eax),%%edx\n\tleal 12(%%esi),%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 4(%%esi)\n\t.cfi_adjust_cfa_offset 4\n\tfstps 16(%%esi)\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tmovl $3,12(%%esi)\n\t"
        "call " NFS_ASM_CODE(6339920) "\n\taddl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret $4"
        : : : "memory");
}

bool IntegerEqualsKey(int integer, const volatile unsigned* payload) {
    unsigned char equal;
    asm volatile("fildl %1\n\tflds %2\n\tfucompp\n\tfnstsw %%ax\n\t"
                 "testb $0x44,%%ah\n\tsetnp %0"
        : "=qm"(equal) : "m"(integer), "m"(*payload)
        : "eax", "cc", "st", "st(1)", "memory");
    return equal != 0;
}
bool KeyIsNaN(const volatile unsigned* payload) {
    unsigned char unordered;
    asm volatile("flds %1\n\tfld %%st(0)\n\tfxch %%st(1)\n\tfucompp\n\tfnstsw %%ax\n\t"
                 "testb $0x44,%%ah\n\tsetp %0"
        : "=qm"(unordered) : "m"(*payload)
        : "eax", "cc", "st", "st(1)", "memory");
    return unordered != 0;
}
Value* FindString(TableStorage* table, const ResizeNode* node) {
    const unsigned exponent = table->hashExponent;
    const unsigned text = Word(node, 4);
    const unsigned mask = (1u << (exponent & 31u)) - 1u;
    const unsigned slot = mask & Word(reinterpret_cast<void*>(text), 8);
    auto* walk = reinterpret_cast<ResizeNode*>(Offset(table->nodes, slot * 20u));
    for (;;) {
        if (Word(walk, 0) == 4u && Word(walk, 4) == text)
            return &walk->value;
        walk = Field<ResizeNode*>(walk, 0x10);
        if (walk == nullptr) return NilObject();
    }
}
void CopyValue(Value* destination, const void* source) {
    Field<unsigned>(destination, 0) = Word(source, 0);
    Field<unsigned>(destination, 4) = Word(source, 4);
}
} // namespace

void TableResizing::ResizeArray(TableStorage* table, int size,
                               ValueStack* const volatile& stateCell) {
    TableStorage* volatile heldTable = table;
    volatile int heldSize = size;
    ArrayAllocation allocation;
    allocation.stateCell = &stateCell;
    allocation.was = heldTable->arrayCount << 3;
    allocation.block = heldTable->array;
    allocation.wanted = static_cast<unsigned>(heldSize) * 8u;
    heldTable->array = static_cast<Value*>(AllocateArray(&allocation));
    for (int index = static_cast<int>(heldTable->arrayCount); index < heldSize; ++index)
        Field<unsigned>(heldTable->array, static_cast<unsigned>(index) * 8u) = 0;
    heldTable->arrayCount = static_cast<unsigned>(heldSize);
}

void TableResizing::RebuildNodes(ValueStack* state, TableStorage* table,
                                const volatile int& exponentCell) {
    ValueStack* volatile heldState = state;
    TableStorage* volatile heldTable = table;
    const int exponent = exponentCell;
    const unsigned count = 1u << (static_cast<unsigned>(exponent) & 31u);
    if (exponent > 0x18)
        RunError_613880(heldState, reinterpret_cast<const char*>(NFS_AT(rdata_008A40DC)));
    if (exponentCell == 0) {
        heldTable->nodes = static_cast<TableNode*>(Offset(Field<void*>(heldState, 0x10), 0x40));
    } else {
        heldTable->nodes = static_cast<TableNode*>(BlockAllocator::Resize(
            heldState, nullptr, 0u, count * 20u, 0x11));
        if (static_cast<int>(count) > 0) {
            unsigned offset = 0;
            unsigned remaining = count;
            do {
                Field<unsigned>(heldTable->nodes, offset + 0x10) = 0;
                Field<unsigned>(heldTable->nodes, offset) = 0;
                Field<unsigned>(heldTable->nodes, offset + 8) = 0;
                offset += 20u;
            } while (--remaining != 0);
        }
    }
    const unsigned char finalExponent = *reinterpret_cast<const volatile unsigned char*>(&exponentCell);
    TableNode* const tailNodes = heldTable->nodes;
    heldTable->hashExponent = finalExponent;
    heldTable->freeNode = static_cast<TableNode*>(Offset(tailNodes, count * 20u - 20u));
}

// 60BA20: hold EAX and borrow original S4/S8/S12 without copying them.
__attribute__((naked, noipa)) void TableResizing::ResizeEntry(ValueStack*, TableStorage*, int) {
    asm volatile("leal 4(%%esp),%%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[resize]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [resize] "i"(&TableResizing::Resize) : "memory");
}

void TableResizing::Resize(int arraySize, const TableResizeArguments& arguments) {
    ValueStack* volatile initialState = arguments.state;
    TableStorage* volatile heldTable = arguments.table;
    volatile int heldSize = arraySize;
    const int oldArraySize = static_cast<int>(heldTable->arrayCount);
    const unsigned oldExponent = heldTable->hashExponent;
    ResizeNode dummy;
    ResizeNode* oldNodes = reinterpret_cast<ResizeNode*>(heldTable->nodes);
    if (oldExponent == 0) {
        for (unsigned offset = 0; offset != 20; offset += 4)
            Field<unsigned>(&dummy, offset) = Word(oldNodes, offset);
        oldNodes = &dummy;
        Field<unsigned>(Field<void*>(initialState, 0x10), 0x40) = 0;
        Field<unsigned>(Field<void*>(initialState, 0x10), 0x48) = 0;
    }
    if (heldSize > oldArraySize) {
        ValueStack* volatile outgoingState = initialState;
        ResizeArray(heldTable, heldSize, outgoingState);
    }
    volatile int outgoingExponent = arguments.hashExponent;
    RebuildNodes(initialState, heldTable, outgoingExponent);

    const bool shrinking = heldSize < oldArraySize;
    if (shrinking) {
        heldTable->arrayCount = static_cast<unsigned>(heldSize);
        unsigned offset = static_cast<unsigned>(heldSize) * 8u;
        unsigned key = static_cast<unsigned>(heldSize) + 1u;
        unsigned remaining = static_cast<unsigned>(oldArraySize) - static_cast<unsigned>(heldSize);
        do {
            Value* const slot = static_cast<Value*>(Offset(heldTable->array, offset));
            if (Word(slot, 0) != 0) {
                Value* landing = static_cast<Value*>(TableKeyLookup::FindInteger(heldTable, static_cast<int>(key)));
                if (landing == NilObject()) {
                    NumberInsertion insertion;
                    insertion.arguments = &arguments;
                    insertion.table = heldTable;
                    insertion.index = static_cast<int>(key);
                    landing = InsertNumber(&insertion);
                }
                CopyValue(landing, slot);
            }
            offset += 8u;
            ++key;
        } while (--remaining != 0);
    }
    ValueStack* volatile finalState = arguments.state;
    if (shrinking) {
        ShrinkAllocation allocation{finalState, heldTable,
            static_cast<unsigned>(oldArraySize) * 8u, static_cast<unsigned>(heldSize) * 8u};
        heldTable->array = static_cast<Value*>(ShrinkArray(&allocation));
    }
    const unsigned oldNodeCount = 1u << (oldExponent & 31u);
    for (int index = static_cast<int>(oldNodeCount - 1u); index >= 0; --index) {
        auto* const node = static_cast<ResizeNode*>(Offset(oldNodes, static_cast<unsigned>(index) * 20u));
        if (Word(node, 8) == 0) continue;
        Value* landing;
        const unsigned keyType = Word(node, 0);
        if (keyType == 3) {
            const int integer = math::IntegerConversion::ToInt32FromFloatBits(Word(node, 4));
            if (IntegerEqualsKey(integer, &node->key.payload))
                landing = static_cast<Value*>(TableKeyLookup::FindInteger(heldTable, integer));
            else landing = FindAny(heldTable, node);
        } else if (keyType == 4) {
            landing = FindString(heldTable, node);
        } else landing = FindAny(heldTable, node);
        heldTable->cacheFlags = 0;
        if (landing == NilObject()) {
            const unsigned freshType = Word(node, 0);
            if (freshType == 0)
                RunError_613880(finalState, reinterpret_cast<const char*>(NFS_AT(rdata_008A4100)));
            else if (freshType == 3 && KeyIsNaN(&node->key.payload))
                RunError_613880(finalState, reinterpret_cast<const char*>(NFS_AT(rdata_008A40EC)));
            landing = TableInsertion::Insert(finalState, heldTable, &node->key);
        }
        CopyValue(landing, &node->value);
    }
    if (oldExponent != 0)
        BlockAllocator::Resize(finalState, oldNodes, oldNodeCount * 20u, 0u, 0x11);
}
void TableResizing::Rehash(TableStorage* table, ValueStack* const volatile& stateCell) {
    asm volatile("" : "+r"(table) : : "memory");
    int hashCount;
    int arrayCount;
    TableInsertion::Measure(table, &arrayCount, &hashCount);
    const int exponent = ObjectSizeEncoding::FloorLog2(static_cast<unsigned>(hashCount)) + 1;
    // Native60BCCE reads the caller's state after both measurements.
    TableResizeArguments arguments{stateCell, table, exponent};
    Resize(arrayCount, arguments);
}

} // namespace nfs::lua

NFS_BIND_CODE(0x0060ba20, nfs::lua::TableResizing::ResizeEntry);
NFS_DIAGNOSTIC_CODE(0x0060ba20, nfs::lua::TableResizing::ResizeEntry);
