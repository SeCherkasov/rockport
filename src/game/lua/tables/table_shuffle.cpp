#include "game/lua/tables/table_key_lookup.h"
#include "game/lua/tables/table_shuffle.h"
#include "game/lua/tables/table_length.h"
#include "game/lua/tables/table_insertion.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"

namespace nfs::math {
unsigned RandomBelow(unsigned bound);
}
namespace nfs::lua {

struct TableShuffle::Exchange {
    ValueStack* state;
    volatile unsigned first;
    unsigned drawn;
    Value* after;
    TableStorage* table;
    Value keys[2];
};
namespace {
unsigned Bits(const void* value) { return reinterpret_cast<unsigned>(value); }
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
Value* Offset(Value* value, unsigned bytes) {
    return reinterpret_cast<Value*>(Bits(value) + bytes);
}
volatile ValueStack& Stack(ValueStack* state) { return *state; }
volatile Value& Slot(const Value* value) { return *const_cast<Value*>(value); }
Value* Missing() { return reinterpret_cast<Value*>(NFS_AT(rdata_008A3C00, 0x5c)); }
}  // namespace

int TableShuffle::Run(ValueStack* state) {
    Value* const given = Stack(state).base;
    if (Bits(given) >= Bits(Stack(state).top) || Bits(given) == 0 || Slot(given).kind != 5)
        return 0;
    const int length = TableLength::Get(state, 1);
    if (length <= 0) return 0;
    unsigned sweeps = static_cast<unsigned>(length);
    do {
        unsigned first = 1;
        while (Signed(first) < length) {
            const unsigned drawn = math::RandomBelow(static_cast<unsigned>(length)) + 1u;
            if (drawn != first) Swap(state, first, drawn);
            first += 1u;
        }
    } while (--sweeps != 0);
    return 0;
}

void TableShuffle::Swap(ValueStack* state, unsigned& first, unsigned drawn) {
    Exchange exchange;
    exchange.state = state;
    exchange.first = first;
    exchange.drawn = drawn;
    Value* place = PushPairAndFindFirst(&exchange);
    if (place == Missing()) place = CreateIntegerSlot(&exchange, Signed(exchange.first), &exchange.keys[0]);
    Value* const firstSource = Offset(exchange.after, 0xfffffff8u);
    Slot(place).kind = Slot(firstSource).kind;
    Slot(place).payload = Slot(firstSource).payload;

    Value* const top = Stack(state).top;
    Value* const base = Stack(state).base;
    Value* const after = Offset(top, 0xfffffff8u);
    Stack(state).top = after;
    auto* const table = reinterpret_cast<TableStorage*>(Slot(base).payload);
    place = FindSecond(&exchange, table, after);
    if (place == Missing()) place = CreateIntegerSlot(&exchange, Signed(drawn), &exchange.keys[1]);
    Value* const secondSource = Offset(exchange.after, 0xfffffff8u);
    const unsigned kind = Slot(secondSource).kind;
    first = exchange.first;
    Slot(place).kind = kind;
    Slot(place).payload = Slot(secondSource).payload;
    Stack(state).top = Offset(Stack(state).top, 0xfffffff8u);
}

Value* __attribute__((noipa, optimize("no-omit-frame-pointer")))
TableShuffle::PushPairAndFindFirst(Exchange* exchange) {
    static_assert(offsetof(Exchange, first) == 4);
    static_assert(offsetof(Exchange, drawn) == 8);
    static_assert(offsetof(Exchange, after) == 12);
    static_assert(offsetof(Exchange, table) == 16);
    static_assert(offsetof(Exchange, keys) == 20);
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    Value* found;
    // All three two-word lookup packets stay pending through both copies and
    // top publications. The third lookup uses the first index, not the draw.
    asm volatile(
        "mov (%%edi),%%esi\n\tmov 12(%%esi),%%eax\n\tmov 4(%%eax),%%ecx\n\t"
        "push 4(%%edi)\n\tpush %%ecx\n\tcall %P[find]\n\t"
        "mov (%%eax),%%edx\n\tmov 8(%%esi),%%ecx\n\tmov %%edx,(%%ecx)\n\t"
        "mov 4(%%eax),%%eax\n\tmov %%eax,4(%%ecx)\n\t"
        "mov 8(%%esi),%%edx\n\tmov 12(%%esi),%%ecx\n\tadd $8,%%edx\n\t"
        "mov %%edx,8(%%esi)\n\tmov %%edx,12(%%edi)\n\tmov 4(%%ecx),%%edx\n\t"
        "push 8(%%edi)\n\tpush %%edx\n\tcall %P[find]\n\t"
        "mov (%%eax),%%ecx\n\tmov 12(%%edi),%%edx\n\tmov %%ecx,(%%edx)\n\t"
        "mov 4(%%eax),%%ecx\n\tmov %%ecx,4(%%edx)\n\t"
        "mov 8(%%esi),%%edx\n\tmov 12(%%esi),%%ecx\n\tadd $8,%%edx\n\t"
        "mov %%edx,8(%%esi)\n\tmov 4(%%ecx),%%ecx\n\tmov %%ecx,16(%%edi)\n\t"
        "push 4(%%edi)\n\tpush %%ecx\n\tmov %%edx,12(%%edi)\n\t"
        "call %P[find]\n\tadd $24,%%esp"
        : "=a"(found)
        : "D"(exchange), [find] "i"(&TableKeyLookup::FindInteger)
        : "esi", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return found;
}

Value* __attribute__((noipa, optimize("no-omit-frame-pointer")))
TableShuffle::FindSecond(Exchange* exchange, TableStorage* table, Value* after) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    Value* found;
    asm volatile(
        "mov %[table],%%ecx\n\tmov %%ecx,16(%%edi)\n\tmov %[after],%%edx\n\t"
        "push 8(%%edi)\n\tpush %%ecx\n\tmov %%edx,12(%%edi)\n\t"
        "call %P[find]\n\tadd $8,%%esp"
        : "=a"(found)
        : "D"(exchange), [table] "m"(table), [after] "m"(after), [find] "i"(&TableKeyLookup::FindInteger)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return found;
}

Value* __attribute__((noipa, optimize("no-omit-frame-pointer")))
TableShuffle::CreateIntegerSlot(Exchange* exchange, int key, Value* keyCell) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    Value* found;
    // Round to the key's physical float cell only after key/table are pushed;
    // publish kind 3 after the state word completes the insertion packet.
    asm volatile(
        "fildl %[key]\n\tpush %%esi\n\tpush 16(%%edi)\n\t"
        "fstps 4(%%esi)\n\tpush (%%edi)\n\tmovl $3,(%%esi)\n\t"
        "call %P[insert]\n\tadd $12,%%esp"
        : "=a"(found)
        : "D"(exchange), "S"(keyCell), [key] "m"(key), [insert] "i"(&TableInsertion::Insert)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return found;
}

}  // namespace nfs::lua
