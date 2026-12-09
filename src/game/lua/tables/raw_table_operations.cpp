#include "game/lua/tables/table_key_lookup.h"
#include "game/lua/tables/raw_table_operations.h"
#include "game/lua/tables/table_insertion.h"
#include "game/lua/errors/runtime_error.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {

struct __attribute__((may_alias)) RawTableOperations::FindArguments {
    ValueStack* volatile state;
    TableStorage* volatile table;
    const Value* volatile key;
};
struct __attribute__((may_alias)) RawTableOperations::IndexArguments {
    ValueStack* volatile state;
    volatile int index;
};
struct __attribute__((may_alias)) RawTableOperations::IntegerArguments {
    ValueStack* volatile state;
    volatile int index;
    volatile int key;
};
struct __attribute__((may_alias)) RawTableOperations::RegistryArguments {
    ValueStack* volatile state;
    const char* volatile name;
};

namespace {
Value* Offset(Value* value, unsigned bytes) {
    return reinterpret_cast<Value*>(reinterpret_cast<unsigned>(value) + bytes);
}
const Value* Nil() {
    return reinterpret_cast<const Value*>(NFS_AT(rdata_008A3C00,
        __builtin_offsetof(::nfs::copy::Rdata_008A3C00, field_5C)));
}
TableStorage* TableBody(const Value* slot) {
    return reinterpret_cast<TableStorage*>(static_cast<const volatile Value*>(slot)->payload);
}
unsigned CopyWords(Value* destination, const Value* source) {
    auto& to = *static_cast<volatile Value*>(destination);
    const auto& from = *static_cast<const volatile Value*>(source);
    to.kind = from.kind;
    const unsigned payload = from.payload;
    to.payload = payload;
    return payload;
}
Value* MoveTop(ValueStack* state, unsigned bytes) {
    auto& current = *static_cast<volatile ValueStack*>(state);
    Value* const top = Offset(current.top, bytes);
    current.top = top;
    return top;
}
bool IsUnordered(const volatile unsigned& bits) {
    unsigned short status;
    __asm__ volatile("flds %[bits]\n\tfld %%st(0)\n\tfucompp\n\tfnstsw %%ax"
        : "=a"(status) : [bits] "m"(bits) : "st", "st(1)");
    return (status & 0x4400u) == 0x4400u;
}
}

Value* RawTableOperations::FindOrInsertIncoming(FindArguments* arguments) {
    const Value* const key = arguments->key;
    TableStorage* const table = arguments->table;
    auto* const found = static_cast<Value*>(TableKeyLookup::Lookup(table, key));
    table->cacheFlags = 0;
    if (found != Nil()) return found;

    const auto& value = *static_cast<const volatile Value*>(key);
    const unsigned kind = value.kind;
    ValueStack* const state = arguments->state;
    if (kind == 0) {
        RuntimeError::Format(state, reinterpret_cast<const char*>(NFS_AT(rdata_008A4100)));
    } else if (kind == 3 && IsUnordered(value.payload)) {
        RuntimeError::Format(state, reinterpret_cast<const char*>(NFS_AT(rdata_008A40EC)));
    }
    return TableInsertion::Insert(state, table, key);
}

unsigned RawTableOperations::ReplaceTopIncoming(IndexArguments* arguments) {
    ValueStack* const state = arguments->state;
    const int index = arguments->index;
    const Value* const table = state->Index(index);
    Value* const key = Offset(static_cast<volatile ValueStack*>(state)->top, 0u - 8u);
    const Value* const value = static_cast<Value*>(TableKeyLookup::Lookup(TableBody(table), key));
    return CopyWords(key, value);
}

Value* RawTableOperations::PushIntegerIncoming(IntegerArguments* arguments) {
    ValueStack* const state = arguments->state;
    const int index = arguments->index;
    const Value* const table = state->Index(index);
    const int key = arguments->key;
    TableStorage* const body = TableBody(table);
    const auto* const value = static_cast<const volatile Value*>(TableKeyLookup::FindInteger(body, key));
    // The kind is read before the destination top is acquired.
    const unsigned kind = value->kind;
    Value* const top = static_cast<volatile ValueStack*>(state)->top;
    auto& destination = *static_cast<volatile Value*>(top);
    destination.kind = kind;
    destination.payload = value->payload;
    return MoveTop(state, 8u);
}

Value* RawTableOperations::SetTopPairIncoming(IndexArguments* arguments) {
    ValueStack* const state = arguments->state;
    const int index = arguments->index;
    const Value* const table = state->Index(index);
    Value* const top = static_cast<volatile ValueStack*>(state)->top;
    Value* const cell = FindOrInsert(state, TableBody(table), Offset(top, 0u - 16u));
    CopyWords(cell, Offset(top, 0u - 8u));
    return MoveTop(state, 0u - 16u);
}

Value* RawTableOperations::SetIntegerIncoming(IntegerArguments* arguments) {
    ValueStack* const state = arguments->state;
    const int index = arguments->index;
    const Value* const table = state->Index(index);
    const int key = arguments->key;
    TableStorage* const body = TableBody(table);
    Value* const value = Offset(static_cast<volatile ValueStack*>(state)->top, 0u - 8u);
    auto* cell = static_cast<Value*>(TableKeyLookup::FindInteger(body, key));
    if (cell == Nil()) {
        Value made;
        // Lookup may replace the original key word; conversion reads it again.
        __asm__ volatile("fildl %[key]\n\tfstps %[number]"
            : [number] "=m"(made.payload) : [key] "m"(arguments->key) : "st", "memory");
        made.kind = 3;
        cell = TableInsertion::Insert(state, body, &made);
    }
    CopyWords(cell, value);
    return MoveTop(state, 0u - 8u);
}

void RawTableOperations::MoveFirstToIntegerKeyIncoming(IntegerArguments* arguments) {
    static_assert(sizeof(IntegerArguments) == 12);
    static_assert(__builtin_offsetof(IntegerArguments, key) == 8);
    const int key = arguments->key;
    if (key < 0) return;

    ValueStack* const state = arguments->state;
    int index = arguments->index;
    auto& stack = *static_cast<volatile ValueStack*>(state);
    if (index <= 0 && index > -10000) {
        const unsigned top = reinterpret_cast<unsigned>(stack.top);
        const unsigned base = reinterpret_cast<unsigned>(stack.base);
        const int count = __builtin_bit_cast(int, top - base) >> 3;
        index = __builtin_bit_cast(int, static_cast<unsigned>(index) +
            static_cast<unsigned>(count) + 1u);
    }
    const Value* const table = index > 0
        ? Offset(stack.base, static_cast<unsigned>(index) * 8u - 8u)
        : state->PseudoIndex(index);
    const Value* const first = TableKeyLookup::FindInteger(TableBody(table), 1);
    Value* const top = stack.top;
    CopyWords(top, first);
    MoveTop(state, 8u);
    SetInteger(state, index, key);

    // The callback can replace the original key word. Native 60FCBF reads it
    // again before acquiring the destination and keeps it wide until FSTP32.
    long double number;
    __asm__ volatile("fildl %[key]" : "=t"(number)
        : [key] "m"(arguments->key) : "memory");
    auto& destination = *static_cast<volatile Value*>(stack.top);
    destination.kind = 3;
    __asm__ volatile("fstps %[number]" : [number] "=m"(destination.payload)
        : "t"(number) : "st", "memory");
    MoveTop(state, 8u);
    SetInteger(state, index, 1);
}

unsigned RawTableOperations::PushRegistryIncoming(RegistryArguments* arguments) {
    const char* const name = arguments->name;
    ValueStack* const state = arguments->state;
    state->PushString(name);
    SharedValues* const shared = static_cast<volatile ValueStack*>(state)->shared;
    Value* const slot = Offset(static_cast<volatile ValueStack*>(state)->top, 0u - 8u);
    auto* const table = reinterpret_cast<TableStorage*>(
        static_cast<volatile SharedValues*>(shared)->registry.payload);
    const Value* const value = static_cast<Value*>(TableKeyLookup::Lookup(table, slot));
    return CopyWords(slot, value);
}

} // namespace nfs::lua
