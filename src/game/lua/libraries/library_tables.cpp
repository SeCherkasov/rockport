#include "game/lua/tables/table_key_lookup.h"
#include "game/lua/libraries/library_tables.h"
#include "game/lua/tables/raw_table_operations.h"
#include "game/lua/tables/table_access.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
namespace {
unsigned Address(const void* value) { return reinterpret_cast<unsigned>(value); }
Value* Offset(Value* value, unsigned bytes) {
    return reinterpret_cast<Value*>(Address(value) + bytes);
}
volatile ValueStack& Stack(ValueStack* state) { return *state; }
volatile Value& Slot(Value* value) { return *value; }
TableStorage* Registry(SharedValues* shared) {
    return reinterpret_cast<TableStorage*>(Slot(&shared->registry).payload);
}
void Copy(Value* destination, Value* source) {
    Slot(destination).kind = Slot(source).kind;
    Slot(destination).payload = Slot(source).payload;
}
void Assign(ValueStack* state, Value* table, Value* key, Value* value) {
    TableWriteArguments arguments{state, Address(table), key, value};
    TableAccess::Set(arguments);
}
}

int LibraryTables::CreateMetatable(ValueStack* state, const char* name) {
    ValueStack* volatile heldState = state;
    const char* volatile heldName = name;
    heldState->PushString(heldName);
    Value* const key = Offset(Stack(heldState).top, -8u);
    TableStorage* const registry = Registry(Stack(heldState).shared);
    auto* const found = static_cast<Value*>(TableKeyLookup::Lookup(reinterpret_cast<TableStorage*>(registry),
        reinterpret_cast<const Value*>(key)));
    Copy(key, found);

    Value* const last = Offset(Stack(heldState).top, -8u);
    if (last == nullptr || Slot(last).kind != 0) return 0;
    Stack(heldState).top = last;
    TableStorage::PushEmpty(heldState);
    heldState->PushString(heldName);

    Value* top = Stack(heldState).top;
    Copy(top, Offset(top, -16u));
    top = Offset(Stack(heldState).top, 8u);
    SharedValues* const shared = Stack(heldState).shared;
    Stack(heldState).top = top;
    Value* slot = RawTableOperations::FindOrInsert(heldState, Registry(shared),
                                                 Offset(top, -16u));
    Copy(slot, Offset(top, -8u));

    top = Offset(Stack(heldState).top, -16u);
    Stack(heldState).top = top;
    Copy(top, Offset(top, -8u));
    Stack(heldState).top = Offset(Stack(heldState).top, 8u);
    heldState->PushString(heldName);

    SharedValues* const freshShared = Stack(heldState).shared;
    top = Stack(heldState).top;
    TableStorage* const freshRegistry = Registry(freshShared);
    slot = RawTableOperations::FindOrInsert(heldState, freshRegistry,
                                           Offset(top, -16u));
    Copy(slot, Offset(top, -8u));
    Stack(heldState).top = Offset(Stack(heldState).top, -16u);
    return 1;
}

Value* LibraryTables::EnsureSelfIndexed(ValueStack* state, const char* name) {
    ValueStack* volatile heldState = state;
    if (CreateMetatable(heldState, name) == 0) return nullptr;
    heldState->PushString(reinterpret_cast<const char*>(
        ::nfs::copy::raw::rdata_008A4454));
    Value* const current = Stack(heldState).top;
    Copy(current, Offset(current, -16u));
    Value* const above = Offset(Stack(heldState).top, 8u);
    Stack(heldState).top = above;
    Assign(heldState, Offset(above, -24u), Offset(above, -16u), Offset(above, -8u));
    Value* const top = Offset(Stack(heldState).top, -16u);
    Stack(heldState).top = top;
    return top;
}

void LibraryTables::EnsureNamespace(ValueStack* state, const char* name) {
    if (name == nullptr) return;
    ValueStack* volatile heldState = state;
    const char* volatile heldName = name;
    heldState->PushString(heldName);
    heldState->GetTable(-10001);
    Value* const last = Offset(Stack(heldState).top, -8u);
    if (last == nullptr || Slot(last).kind != 0) return;
    Stack(heldState).top = last;
    TableStorage::PushEmpty(heldState);
    heldState->PushString(heldName);
    Value* const current = Stack(heldState).top;
    Copy(current, Offset(current, -16u));
    Value* const above = Offset(Stack(heldState).top, 8u);
    Stack(heldState).top = above;
    Assign(heldState, &heldState->globals, Offset(above, -16u), Offset(above, -8u));
    Stack(heldState).top = Offset(Stack(heldState).top, -16u);
}
}  // namespace nfs::lua
