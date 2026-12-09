#include "game/lua/tables/table_key_layout.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"

namespace nfs::lua {
struct __attribute__((may_alias)) TableKeyLayout::MainArguments {
    TableStorage* volatile table;
    const volatile Value* volatile key;
};
struct __attribute__((may_alias)) TableKeyLayout::PartitionArguments {
    volatile int total;
    volatile int* volatile arrayCount;
    volatile int* volatile hashCount;
};

namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

struct __attribute__((may_alias)) StringHash {
    unsigned char unknown00[8];
    volatile unsigned hash;
};
static_assert(offsetof(StringHash, hash) == 8);

TableNode* NodeAt(TableNode* nodes, unsigned index) {
    return reinterpret_cast<TableNode*>(reinterpret_cast<unsigned>(nodes) + index * 20u);
}
unsigned NodeCount(unsigned exponent) { return 1u << (exponent & 31u); }
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
unsigned Bits(int value) { return __builtin_bit_cast(unsigned, value); }
}  // namespace

int TableKeyLayout::ArrayIndex(const volatile Value* key) {
    if (key->kind == 3) {
        const int index = ::nfs::math::IntegerConversion::ToInt32(
            __builtin_bit_cast(float, key->payload));
        // Conversion may change the original key: compare its fresh binary32
        // value with the held integer before accepting the array partition.
        if (static_cast<long double>(index) ==
                static_cast<long double>(__builtin_bit_cast(float, key->payload)) &&
            index >= 1 && ((static_cast<unsigned>(index) - 1u) & 0xff000000u) == 0) {
            return index;
        }
    }
    return -1;
}

TableNode* TableKeyLayout::NumberNode(
    TableStorage* table, const volatile unsigned& numberBits) {
    const unsigned exponent = table->hashExponent;
    const unsigned incoming = numberBits;
    // Native FADD is rounded to a 32-bit cell before its bits are divided.
    union { float value; unsigned bits; } volatile rounded;
    rounded.value = __builtin_bit_cast(float, incoming) + NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    const unsigned hash = rounded.bits;
    TableNode* const nodes = table->nodes;
    const unsigned divisor = (NodeCount(exponent) - 1u) | 1u;
    return NodeAt(nodes, hash % divisor);
}

TableNode* TableKeyLayout::MainNodeArguments(MainArguments* incoming) {
    static_assert(offsetof(MainArguments, key) == 4);
    const volatile Value* const key = incoming->key;
    const unsigned kind = key->kind;
    if (kind == 3) {
        const unsigned numberBits = key->payload;
        TableStorage* const table = incoming->table;
        return NumberNode(table, numberBits);
    }
    TableStorage* const table = incoming->table;
    const unsigned size = NodeCount(table->hashExponent);
    const unsigned payload = key->payload;
    if (kind == 4) {
        const unsigned hash = reinterpret_cast<StringHash*>(payload)->hash;
        return NodeAt(table->nodes, (size - 1u) & hash);
    }
    if (kind == 1) return NodeAt(table->nodes, (size - 1u) & payload);
    if (kind == 2) {
        TableNode* const nodes = table->nodes;
        return NodeAt(nodes, payload % ((size - 1u) | 1u));
    }
    const unsigned index = payload % ((size - 1u) | 1u);
    return NodeAt(table->nodes, index);
}

int TableKeyLayout::ChooseArrayArguments(
    const volatile int* bands, PartitionArguments* incoming) {
    static_assert(offsetof(PartitionArguments, arrayCount) == 4);
    static_assert(offsetof(PartitionArguments, hashCount) == 8);
    unsigned sum = Bits(bands[0]);
    unsigned recorded = sum;
    int best = sum != 0 ? 0 : -1;
    volatile int* count = incoming->arrayCount;
    const int limit = *count;
    if (Signed(sum) < limit) {
        const volatile int* band = reinterpret_cast<const volatile int*>(
            reinterpret_cast<unsigned>(bands) + 4u);
        unsigned index = 0;
        for (;;) {
            const unsigned width = NodeCount(index);
            if (limit < Signed(width)) break;
            const int here = *band;
            if (here > 0) {
                sum += Bits(here);
                if (Signed(sum) >= Signed(width)) {
                    best = Signed(index + 1u);
                    recorded = sum;
                }
            }
            count = incoming->arrayCount;
            const int currentCount = *count;
            band = reinterpret_cast<const volatile int*>(reinterpret_cast<unsigned>(band) + 4u);
            ++index;
            if (Signed(sum) >= currentCount) break;
        }
    }
    const unsigned remaining = Bits(incoming->total) - recorded;
    volatile int* const hashCount = incoming->hashCount;
    *hashCount = Signed(remaining);
    const int size = best == -1 ? 0 : Signed(NodeCount(Bits(best)));
    count = incoming->arrayCount;
    *count = size;
    return size;
}

TableNode* TableKeyLayout::MainNode(TableStorage*, const Value*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&MainNodeArguments));
}
int TableKeyLayout::ChooseArray(const volatile int*, int, volatile int*, volatile int*) {
    asm volatile("leal 8(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&ChooseArrayArguments));
}
}  // namespace nfs::lua
