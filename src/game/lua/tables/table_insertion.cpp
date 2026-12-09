#include "game/lua/tables/table_insertion.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/lua/memory/object_size_encoding.h"
#include "game/lua/tables/table_key_layout.h"
#include "game/lua/tables/table_key_lookup.h"
#include "game/lua/tables/table_resizing.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
struct __attribute__((may_alias)) TableInsertion::Node {
    volatile Value key;
    volatile Value value;
    Node* volatile next;
};
struct __attribute__((may_alias)) TableInsertion::InsertArguments {
    volatile unsigned stateWord;
    volatile unsigned tableWord;
    const Value* volatile key;
};
struct __attribute__((may_alias)) TableInsertion::IntegerArguments {
    ValueStack* volatile state;
    TableStorage* volatile table;
    volatile int key;
};
struct __attribute__((may_alias)) TableInsertion::MeasureArguments {
    volatile unsigned tableWord;
    volatile unsigned arrayWord;
    int* volatile hashCount;
};
namespace {
unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
template<class T> T* Offset(T* pointer, unsigned bytes) {
    return reinterpret_cast<T*>(Bits(pointer) + bytes);
}
int IntegerLength(unsigned value) {
    const auto* table = reinterpret_cast<const volatile unsigned char*>(NFS_AT(rdata_008A3FC7));
    if (value >= 0x10000u) {
        if (value >= 0x1000000u) return table[value >> 24] + 24;
        return table[(value >> 16) & 0xffu] + 16;
    }
    if (value >= 0x100u) return table[(value >> 8) & 0xffu] + 8;
    return value == 0 ? -1 : table[value & 0xffu];
}
}  // namespace

Value* TableInsertion::InsertIntegerIncoming(IntegerArguments* incoming) {
    static_assert(sizeof(IntegerArguments) == 12);
    static_assert(offsetof(IntegerArguments, key) == 8);
    const int key = incoming->key;
    TableStorage* const table = incoming->table;
    Value* const cell = TableKeyLookup::FindInteger(table, key);
    const auto* const nil = reinterpret_cast<Value*>(NFS_AT(rdata_008A3C00,
        __builtin_offsetof(::nfs::copy::Rdata_008A3C00, field_5C)));
    if (cell != nil) return cell;

    // Lookup may change the original key cell. Round its fresh signed value
    // once to F32, keeping the original state read between FILD and FSTP.
    long double number;
    asm volatile("fildl %[key]" : "=t"(number)
        : [key] "m"(incoming->key) : "memory");
    ValueStack* const state = incoming->state;
    Value made;
    asm volatile("fstps %[number]" : [number] "=m"(made.payload)
        : "t"(number) : "st", "memory");
    made.kind = 3;
    return Insert(state, table, &made);
}

// The inspected word is read while the two MainNode arguments are pending.
TableInsertion::Node* __attribute__((noipa, optimize("no-omit-frame-pointer")))
TableInsertion::FindMain(TableStorage* table, const Value* key, unsigned& kind) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    Node* node;
    unsigned inspected;
    asm volatile("push %%edi\n\tpush %%esi\n\tcall %P[main]\n\t"
        "mov 8(%%eax),%%edx\n\tadd $8,%%esp"
        : "=a"(node), "=d"(inspected)
        : "S"(table), "D"(key), [main] "i"(&TableKeyLayout::MainNode)
        : "ecx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    kind = inspected;
    return node;
}
TableInsertion::Node* __attribute__((noipa, optimize("no-omit-frame-pointer")))
TableInsertion::FindDisplaced(TableStorage* table, Node* place, Node*& free) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    Node* node;
    Node* inspected;
    asm volatile("push %%edi\n\tpush %%esi\n\tcall %P[main]\n\t"
        "mov 20(%%esi),%%edx\n\tadd $8,%%esp"
        : "=a"(node), "=d"(inspected)
        : "S"(table), "D"(place), [main] "i"(&TableKeyLayout::MainNode)
        : "ecx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    free = inspected;
    return node;
}
TableInsertion::Node* TableInsertion::MoveCollision(
    Node* place, Node* main, Node* free) {
    if (main != place) {
        while (main->next != place) main = main->next;
        main->next = free;
        // Five interleaved reads/stores preserve overlapping source/destination.
        free->key.kind = place->key.kind;
        free->key.payload = place->key.payload;
        free->value.kind = place->value.kind;
        free->value.payload = place->value.payload;
        free->next = place->next;
        place->next = nullptr;
        place->value.kind = 0;
        return place;
    }
    free->next = place->next;
    place->next = free;
    return free;
}
bool TableInsertion::ReserveFreeNode(TableStorage* table) {
    auto* free = reinterpret_cast<Node*>(table->freeNode);
    if (free->key.kind == 0) return true;
    auto* const first = reinterpret_cast<Node*>(table->nodes);
    for (;;) {
        free = reinterpret_cast<Node*>(table->freeNode);
        if (free == first) return false;
        free = Offset(free, 0xffffffecu);
        table->freeNode = reinterpret_cast<TableNode*>(free);
        if (free->key.kind == 0) return true;
    }
}

Value* __attribute__((noipa, optimize("no-omit-frame-pointer")))
TableInsertion::RebuildAndFind(TableStorage* table, Node* place,
                              const Value* key, InsertArguments* incoming) {
    Value* result;
    // Measure overwrites original table/key cells. Its three words remain
    // pending through Log2, Resize and Get: nine words, one final ADD36.
    asm volatile(
        "mov %[incoming],%%eax\n\tlea 8(%%eax),%%edx\n\tpush %%edx\n\t"
        "lea 4(%%eax),%%ecx\n\tpush %%ecx\n\tpush %%edi\n\t"
        "movl $1,8(%%esi)\n\tmovl $0,12(%%esi)\n\tmov %%eax,%%esi\n\t"
        "call %P[measure]\n\tmov 8(%%esi),%%eax\n\tpush %%eax\n\t"
        "call %P[log2]\n\tmov (%%esi),%%ecx\n\t"
        "inc %%eax\n\tpush %%eax\n\tmov 4(%%esi),%%eax\n\t"
        "push %%edi\n\tpush %%ecx\n\tcall %P[resize]\n\t"
        "push %%ebx\n\tpush %%edi\n\tcall %P[get]\n\t"
        "add $36,%%esp\n\tmovl $0,(%%eax)"
        : "=a"(result), "+S"(place)
        : "D"(table), "b"(key), [incoming] "m"(incoming),
          [measure] "i"(&TableInsertion::Measure), [log2] "i"(&ObjectSizeEncoding::FloorLog2),
          [resize] "i"(&TableResizing::ResizeEntry), [get] "i"(&TableKeyLookup::Lookup)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
Value* TableInsertion::InsertIncoming(InsertArguments* incoming) {
    static_assert(sizeof(Node) == 20);
    static_assert(offsetof(Node, value) == 8);
    static_assert(offsetof(Node, next) == 16);
    static_assert(sizeof(InsertArguments) == 12);
    const Value* const key = incoming->key;
    auto* const table = reinterpret_cast<TableStorage*>(incoming->tableWord);
    unsigned kind;
    Node* place = FindMain(table, key, kind);
    if (kind != 0) {
        Node* free;
        Node* main = FindDisplaced(table, place, free);
        place = MoveCollision(place, main, free);
    }
    const volatile Value* const source = key;
    place->key.kind = source->kind;
    place->key.payload = source->payload;
    if (!ReserveFreeNode(table)) return RebuildAndFind(table, place, key, incoming);
    return const_cast<Value*>(&place->value);
}

unsigned __attribute__((noipa, optimize("no-omit-frame-pointer")))
TableInsertion::IntegerDistance(Node* node, MeasureArguments* incoming) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    unsigned result;
    // FTOL observes the live node. Its result overwrites the original output
    // pointer cell before FILD and a fresh payload read; valid distance follows.
    asm volatile(
        "flds 4(%%edi)\n\tcall %P[truncate]\n\tmov %%eax,%%ecx\n\t"
        "mov %%ecx,4(%%esi)\n\tfildl 4(%%esi)\n\tflds 4(%%edi)\n\t"
        "fucompp\n\tfnstsw %%ax\n\ttest $0x44,%%ah\n\tjp 1f\n\t"
        "cmp $1,%%ecx\n\tjl 1f\n\tlea -1(%%ecx),%%eax\n\t"
        "test $0xff000000,%%eax\n\tjne 1f\n\ttest %%ecx,%%ecx\n\tjl 1f\n\t"
        "mov %%eax,4(%%esi)\n\tjmp 2f\n\t1: mov $-1,%%eax\n\t2:"
        : "=a"(result)
        : "D"(node), "S"(incoming), [truncate] "i"(&::nfs::math::TruncateX87ToInt64)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
int TableInsertion::MeasureIncoming(MeasureArguments* incoming) {
    static_assert(sizeof(MeasureArguments) == 12);
    auto* table = reinterpret_cast<TableStorage*>(incoming->tableWord);
    const int slots = Signed(table->arrayCount);
    unsigned total = 0;
    int counts[25];
    int taken = 0;
    int run = 0;
    for (; run <= 24; ++run) {
        int end = Signed(1u << (static_cast<unsigned>(run) & 31u));
        if (end > slots) {
            end = slots;
            if (taken >= end) break;
        }
        counts[run] = 0;
        if (taken < end) {
            auto* slot = Offset(table->array, static_cast<unsigned>(taken) * 8u);
            unsigned remaining = static_cast<unsigned>(end) - static_cast<unsigned>(taken);
            taken = end;
            do {
                if (static_cast<volatile Value*>(slot)->kind != 0) {
                    counts[run] = Signed(static_cast<unsigned>(counts[run]) + 1u);
                    ++total;
                    table = reinterpret_cast<TableStorage*>(incoming->tableWord);
                }
                slot = Offset(slot, 8);
            } while (--remaining != 0);
        }
    }
    int* rest = counts + run;
    unsigned remaining = 25u - static_cast<unsigned>(run);
    asm volatile("rep stosl" : "+D"(rest), "+c"(remaining) : "a"(0) : "memory");
    auto* const filled = reinterpret_cast<volatile unsigned*>(incoming->arrayWord);
    *filled = total;
    const unsigned records = 1u << (table->hashExponent & 31u);
    unsigned offset = records * 20u;
    incoming->tableWord = records;
    for (;;) {
        auto* nodes = reinterpret_cast<Node*>(table->nodes);
        offset -= 20u;
        Node* const node = Offset(nodes, offset);
        if (node->value.kind != 0) {
            if (node->key.kind == 3) {
                const unsigned distance = IntegerDistance(node, incoming);
                if (distance != 0xffffffffu) {
                    const int band = IntegerLength(distance) + 1;
                    counts[band] = Signed(static_cast<unsigned>(counts[band]) + 1u);
                    *filled = *filled + 1u;
                }
            }
            ++total;
        }
        const unsigned left = incoming->tableWord - 1u;
        incoming->tableWord = left;
        if (left == 0) break;
    }
    int* const hashCount = incoming->hashCount;
    return TableKeyLayout::ChooseArray(counts, Signed(total),
        reinterpret_cast<int*>(const_cast<unsigned*>(filled)), hashCount);
}
}  // namespace nfs::lua
