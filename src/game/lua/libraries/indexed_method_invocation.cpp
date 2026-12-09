#include "game/lua/tables/table_key_lookup.h"
#include "game/lua/libraries/indexed_method_invocation.h"

#include "game/lua/state/call_execution.h"
#include "game/lua/values/object_associations.h"

namespace nfs::lua {

namespace {
Value* Offset(Value* value, unsigned bytes) {
    return reinterpret_cast<Value*>(reinterpret_cast<unsigned>(value) + bytes);
}
volatile Value& Cell(Value* value) { return *static_cast<volatile Value*>(value); }

int AbsoluteIndex(ValueStack* state, int index) {
    if (index <= 0 && index > -10000) {
        auto& stack = *static_cast<volatile ValueStack*>(state);
        const unsigned top = reinterpret_cast<unsigned>(stack.top);
        const unsigned base = reinterpret_cast<unsigned>(stack.base);
        const int count = __builtin_bit_cast(int, top - base) >> 3;
        return __builtin_bit_cast(int, static_cast<unsigned>(index) +
            static_cast<unsigned>(count) + 1u);
    }
    return index;
}
}  // namespace

int IndexedMethodInvocation::FindIncoming(volatile unsigned* incoming) {
    const int index = __builtin_bit_cast(int, incoming[1]);
    auto* const state = reinterpret_cast<ValueStack*>(incoming[0]);
    if (ObjectAssociations::PushMetatable(state, index) == 0) return 0;

    // The metatable callback can replace the actual original name word.
    const auto* const name = reinterpret_cast<const char*>(incoming[2]);
    state->PushString(name);
    auto& stack = *static_cast<volatile ValueStack*>(state);
    Value* top = stack.top;
    void* const table = reinterpret_cast<void*>(Cell(Offset(top, 0u - 16)).payload);
    Value* const key = Offset(top, 0u - 8);
    auto* const found = static_cast<Value*>(TableKeyLookup::Lookup(reinterpret_cast<TableStorage*>(table),
        reinterpret_cast<const Value*>(key)));
    Cell(key).kind = Cell(found).kind;
    Cell(key).payload = Cell(found).payload;

    top = stack.top;
    Value* const answer = Offset(top, 0u - 8);
    if (answer != nullptr && Cell(answer).kind == 0) {
        stack.top = Offset(top, 0u - 16);
        return 0;
    }

    // Each pair store can alias the top cell. Retain the native forward
    // walk, interleaved copies and unsigned address comparison.
    Value* cursor = Offset(top, 0u - 8);
    while (reinterpret_cast<unsigned>(cursor) < reinterpret_cast<unsigned>(top)) {
        Value* const destination = Offset(cursor, 0u - 8);
        Cell(destination).kind = Cell(cursor).kind;
        Cell(destination).payload = Cell(cursor).payload;
        top = stack.top;
        cursor = Offset(cursor, 8);
    }
    stack.top = Offset(stack.top, 0u - 8);
    return 1;
}

int IndexedMethodInvocation::CallIncoming(volatile unsigned* incoming) {
    auto* const state = reinterpret_cast<ValueStack*>(incoming[0]);
    const int index = AbsoluteIndex(state, __builtin_bit_cast(int, incoming[1]));
    const auto* const name = reinterpret_cast<const char*>(incoming[2]);
    if (Find(state, index, name) == 0) return 0;

    auto& stack = *static_cast<volatile ValueStack*>(state);
    Value* const receiver = index > 0
        ? Offset(stack.base, static_cast<unsigned>(index) * 8u - 8u)
        : state->PseudoIndex(index);
    // Native holds the kind before reading the destination top; payload is
    // read only after publishing that kind, preserving overlapping copies.
    const unsigned kind = Cell(receiver).kind;
    Value* const top = stack.top;
    Cell(top).kind = kind;
    Cell(top).payload = Cell(receiver).payload;
    Value* const raised = Offset(stack.top, 8);
    stack.top = raised;
    CallExecution::Call(state, Offset(raised, 0u - 16), 1);
    return 1;
}

int IndexedMethodInvocation::Find(ValueStack*, int, const char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&FindIncoming) : "memory");
}
int IndexedMethodInvocation::Call(ValueStack*, int, const char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CallIncoming) : "memory");
}

}  // namespace nfs::lua
