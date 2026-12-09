#include "game/lua/values/object_associations.h"
#include "core/hook.h"
#include "game/lua/memory/closure.h"

namespace nfs::lua {
namespace {
struct Arguments {
    ValueStack* volatile state;
    volatile int index;
};
static_assert(offsetof(Arguments, index) == 4);

// Both tables and user data carry their metatable at +8.
struct __attribute__((may_alias)) MetatableHeader {
    unsigned char unknown00[8];
    volatile unsigned metatable;
};
struct __attribute__((may_alias)) SharedMetatable {
    unsigned char unknown00[0x34];
    volatile Value defaultValue;
};
static_assert(offsetof(MetatableHeader, metatable) == 8);
static_assert(offsetof(SharedMetatable, defaultValue) == 0x34);

Value* Top(ValueStack* state) {
    return *reinterpret_cast<Value* volatile*>(&state->top);
}
void SetTop(ValueStack* state, Value* top) {
    *reinterpret_cast<Value* volatile*>(&state->top) = top;
}
Value* Previous(Value* top) {
    return reinterpret_cast<Value*>(reinterpret_cast<unsigned>(top) - 8u);
}
void Advance(ValueStack* state, unsigned delta) {
    SetTop(state, reinterpret_cast<Value*>(reinterpret_cast<unsigned>(Top(state)) + delta));
}
const volatile Value* DefaultMetatable(ValueStack* state) {
    auto* shared = *reinterpret_cast<SharedValues* volatile*>(&state->shared);
    return &reinterpret_cast<SharedMetatable*>(shared)->defaultValue;
}
MetatableHeader* AssociatedObject(Value* value) {
    return reinterpret_cast<MetatableHeader*>(static_cast<volatile Value*>(value)->payload);
}
// Publication of the kind precedes the payload read, including overlapping values.
unsigned PushValue(ValueStack* state, const volatile Value* source) {
    const unsigned kind = source->kind;
    volatile Value* top = Top(state);
    top->kind = kind;
    const unsigned payload = source->payload;
    top->payload = payload;
    Advance(state, 8);
    return payload;
}
__attribute__((noipa)) int PushMetatableArguments(Arguments* arguments) {
    const int index = arguments->index;
    ValueStack* const state = arguments->state;
    volatile Value* value = state->Find(index);
    if (value == nullptr) return 0;
    const unsigned kind = value->kind;
    if (kind != 5 && kind != 7) return 0;
    const unsigned metatable = AssociatedObject(const_cast<Value*>(value))->metatable;
    if (metatable == 0) return 0;
    if (metatable == DefaultMetatable(state)->payload) return 0;
    volatile Value* top = Top(state);
    top->kind = 5;
    top->payload = metatable;
    Advance(state, 8);
    return 1;
}
__attribute__((noipa)) unsigned PushEnvironmentArguments(Arguments* arguments) {
    const int index = arguments->index;
    ValueStack* const state = arguments->state;
    volatile Value* value = state->Index(index);
    const volatile Value* source = &state->globals;
    if (value->kind == 6) {
        auto* closure = reinterpret_cast<LuaClosure*>(value->payload);
        if (closure->header.isNative == 0) source = &closure->environment;
    }
    return PushValue(state, source);
}
__attribute__((noipa)) int SetMetatableArguments(Arguments* arguments) {
    const int index = arguments->index;
    ValueStack* const state = arguments->state;
    volatile Value* value = state->Index(index);
    const volatile Value* source = Previous(Top(state));
    if (source->kind == 0) source = DefaultMetatable(state);
    const unsigned kind = value->kind;
    if (kind != 5 && kind != 7) {
        Advance(state, 0xfffffff8u);
        return 0;
    }
    MetatableHeader* object = AssociatedObject(const_cast<Value*>(value));
    const unsigned metatable = source->payload;
    object->metatable = metatable;
    Advance(state, 0xfffffff8u);
    return 1;
}
__attribute__((noipa)) int SetEnvironmentArguments(Arguments* arguments) {
    const int index = arguments->index;
    ValueStack* const state = arguments->state;
    volatile Value* value = state->Index(index);
    const volatile Value* source = Previous(Top(state));
    SetTop(state, const_cast<Value*>(source));
    if (value->kind != 6) return 0;
    auto* closure = reinterpret_cast<LuaClosure*>(value->payload);
    if (closure->header.isNative != 0) return 0;
    volatile Value* environment = &closure->environment;
    environment->kind = source->kind;
    environment->payload = source->payload;
    return 1;
}
}  // namespace

int ObjectAssociations::PushMetatable(ValueStack*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&PushMetatableArguments));
}
unsigned ObjectAssociations::PushEnvironment(ValueStack*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&PushEnvironmentArguments));
}
int ObjectAssociations::SetMetatable(ValueStack*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&SetMetatableArguments));
}
int ObjectAssociations::SetEnvironment(ValueStack*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&SetEnvironmentArguments));
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x00605f40, nfs::lua::ObjectAssociations::PushMetatable);
NFS_DIAGNOSTIC_CODE(0x00605f40, nfs::lua::ObjectAssociations::PushMetatable);
NFS_BIND_CODE(0x00605fb0, nfs::lua::ObjectAssociations::PushEnvironment);
NFS_DIAGNOSTIC_CODE(0x00605fb0, nfs::lua::ObjectAssociations::PushEnvironment);
NFS_BIND_CODE(0x00606000, nfs::lua::ObjectAssociations::SetMetatable);
NFS_DIAGNOSTIC_CODE(0x00606000, nfs::lua::ObjectAssociations::SetMetatable);
NFS_BIND_CODE(0x00606070, nfs::lua::ObjectAssociations::SetEnvironment);
NFS_DIAGNOSTIC_CODE(0x00606070, nfs::lua::ObjectAssociations::SetEnvironment);
