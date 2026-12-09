#include "game/lua/values/object_associations.h"
#include "game/lua/tables/table_key_lookup.h"
#include "core/hook.h"

namespace nfs::lua {
namespace {
// Both supported Lua object kinds carry the association at the same prefix.
struct __attribute__((may_alias)) AssociatedObject {
    unsigned char unk_00[8];
    volatile unsigned metatable;
};
struct __attribute__((may_alias)) MetatableDefaults {
    unsigned char unk_00[0x34];
    Value fallback;
};
static_assert(offsetof(AssociatedObject, metatable) == 8);
static_assert(offsetof(MetatableDefaults, fallback) == 0x34);

volatile ValueStack& Stack(ValueStack* state) { return *state; }
volatile Value& Words(Value* value) { return *value; }
Value* Offset(Value* value, unsigned bytes) {
    return reinterpret_cast<Value*>(reinterpret_cast<unsigned>(value) + bytes);
}

void PublishNamedLookup(ValueStack* state, const char* name) {
    state->PushString(name);
    Value* const top = Stack(state).top;
    SharedValues* const shared = Stack(state).shared;
    Value* const key = Offset(top, 0xfffffff8u);
    const unsigned table = static_cast<volatile SharedValues*>(shared)->registry.payload;
    const Value* const found = TableKeyLookup::Lookup(
        reinterpret_cast<TableStorage*>(table), key);
    // Lookup may move top; the original key destination remains held.
    const volatile Value& source = *found;
    const unsigned kind = source.kind;
    Words(key).kind = kind;
    const unsigned payload = source.payload;
    Words(key).payload = payload;
}

const volatile Value* SelectMetatable(ValueStack* state, Value* top) {
    const volatile Value* metatable = Offset(top, 0xfffffff8u);
    if (metatable->kind == 0) {
        SharedValues* const shared = Stack(state).shared;
        metatable = &reinterpret_cast<MetatableDefaults*>(shared)->fallback;
    }
    return metatable;
}

void AttachSupportedObject(Value* top, const volatile Value* metatable) {
    Value* const subject = Offset(top, 0xfffffff0u);
    const unsigned kind = Words(subject).kind;
    if (kind != 5 && kind != 7) return;
    const unsigned object = Words(subject).payload;
    const unsigned association = metatable->payload;
    reinterpret_cast<AssociatedObject*>(object)->metatable = association;
}
}  // namespace

Value* ObjectAssociations::SetNamedMetatable(ValueStack* state, const char* name) {
    PublishNamedLookup(state, name);
    Value* const top = Stack(state).top;
    const volatile Value* metatable = SelectMetatable(state, top);
    AttachSupportedObject(top, metatable);
    // The association can alias stack fields: settle its fresh top afterwards.
    Value* const settled = Offset(Stack(state).top, 0xfffffff8u);
    Stack(state).top = settled;
    return settled;
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x006189d0, nfs::lua::ObjectAssociations::SetNamedMetatable);
NFS_DIAGNOSTIC_CODE(0x006189d0, nfs::lua::ObjectAssociations::SetNamedMetatable);
