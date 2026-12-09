#include "game/lua/tables/registry_object_tables.h"

#include "game/lua/tables/table_access.h"
#include "game/lua/tables/table_storage.h"

namespace nfs::lua {
namespace {

Value* Offset(Value* value, unsigned bytes) {
    return reinterpret_cast<Value*>(reinterpret_cast<unsigned>(value) + bytes);
}

volatile ValueStack& Stack(ValueStack* state) { return *state; }

void CopyPair(Value* destination, const Value* source) {
    auto& output = *static_cast<volatile Value*>(destination);
    const auto& input = *static_cast<const volatile Value*>(source);
    output.kind = input.kind;
    output.payload = input.payload;
}

}  // namespace

const Value* RegistryObjectTables::Find(ValueStack* state, const Value* registry,
                                       const Value* key) {
    // The native registry walk is the depth-zero table access operation.
    TableReadArguments arguments{state, registry, key, 0};
    return TableAccess::Get(arguments);
}

Value* RegistryObjectTables::Publish(ValueStack* state, const void* identity) {
    TableStorage::PushEmpty(state);

    auto& stack = Stack(state);
    Value* const key = stack.top;
    auto& keyWords = *static_cast<volatile Value*>(key);
    keyWords.payload = reinterpret_cast<unsigned>(identity);
    keyWords.kind = 2;
    Value* const tableCopy = Offset(stack.top, sizeof(Value));
    stack.top = tableCopy;
    CopyPair(tableCopy, Offset(tableCopy, 0xfffffff0u));

    Value* const top = stack.top;
    SharedValues* const shared = stack.shared;
    Value* const newTop = Offset(top, sizeof(Value));
    TableWriteArguments arguments{state,
        reinterpret_cast<unsigned>(&shared->registry),
        Offset(newTop, 0xfffffff0u), Offset(newTop, 0xfffffff8u)};
    stack.top = newTop;
    TableAccess::Set(arguments);

    Value* const settled = Offset(stack.top, 0xfffffff0u);
    stack.top = settled;
    return settled;
}

Value* RegistryObjectTables::PushHeld(ValueStack* state, const void* identity,
                                      Value* first) {
    auto& stack = Stack(state);
    auto& firstWords = *static_cast<volatile Value*>(first);
    firstWords.kind = 2;
    firstWords.payload = reinterpret_cast<unsigned>(identity);
    Value* const advanced = Offset(stack.top, sizeof(Value));
    SharedValues* const shared = stack.shared;
    Value* const registry = &shared->registry;
    stack.top = advanced;

    const Value* const value = Find(state, registry,
                                  Offset(advanced, 0xfffffff8u));
    Value* const destination = Offset(stack.top, 0xfffffff8u);
    CopyPair(destination, value);

    Value* const last = Offset(stack.top, 0xfffffff8u);
    if (last != nullptr && static_cast<volatile Value*>(last)->kind == 5) {
        return last;
    }
    stack.top = last;
    return Publish(state, identity);
}

Value* RegistryObjectTables::Push(ValueStack* state, const void* identity) {
    // A separate private frame holds both inputs across callbacks which may
    // modify the original public argument cells.
    Value* const first = Stack(state).top;
    return PushHeld(state, identity, first);
}

}  // namespace nfs::lua
