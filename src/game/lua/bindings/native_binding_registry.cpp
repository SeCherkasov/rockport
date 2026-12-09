#include "game/lua/bindings/native_binding_registry.h"
#include "game/lua/libraries/library_tables.h"
#include "game/lua/memory/closure.h"
#include "game/lua/memory/user_data.h"
#include "game/lua/tables/table_access.h"

namespace nfs::lua {
namespace {
Value* Offset(Value* value, unsigned bytes) {
    return reinterpret_cast<Value*>(reinterpret_cast<unsigned>(value) + bytes);
}
} // namespace

Value* NativeBindingRegistry::RegisterClosure(const char* space, const char* name,
    unsigned upvalue, bindings::NativeFunction* body) {
    const NativeClosureBinding arguments{name, upvalue};
    return RegisterClosure(space, arguments, body);
}

Value* NativeBindingRegistry::RegisterProperty(const char* owner, const char* name,
    unsigned getter, unsigned setter, bindings::NativeFunction* body) {
    const NativePropertyBinding arguments{name, getter, setter};
    return RegisterProperty(owner, arguments, body);
}

Value* NativeBindingRegistry::RegisterClosure(const char* space,
    const NativeClosureBinding& actual, bindings::NativeFunction* body) {
    LibraryTables::EnsureNamespace(state_, space);
    state_->PushString(actual.name);
    PushLightUpvalue(actual);
    NativeClosure::Push(state_, reinterpret_cast<void*>(body), 1);
    return Publish(space != nullptr);
}

Value* NativeBindingRegistry::RegisterProperty(const char* owner,
    const NativePropertyBinding& actual, bindings::NativeFunction* body) {
    LibraryTables::EnsureSelfIndexed(state_, owner);
    state_->PushString(actual.name);
    PushPropertyUpvalue(actual);
    NativeClosure::Push(state_, reinterpret_cast<void*>(body), 1);
    return Publish(true);
}

void NativeBindingRegistry::PushLightUpvalue(const NativeClosureBinding& actual) {
    auto* const stack = static_cast<volatile ValueStack*>(state_);
    volatile Value* const slot = stack->top;
    const unsigned upvalue = actual.upvalue;
    slot->kind = 2;
    slot->payload = upvalue;
    // The slot may overlap the state: advance the freshly read top.
    stack->top = Offset(stack->top, 8);
}

void NativeBindingRegistry::PushPropertyUpvalue(const NativePropertyBinding& actual) {
    UserData* const data = UserData::Create(state_, 8);
    auto* const stack = static_cast<volatile ValueStack*>(state_);
    volatile Value* const slot = stack->top;
    const unsigned getter = actual.getter;
    slot->kind = 7;
    slot->payload = reinterpret_cast<unsigned>(data);
    stack->top = Offset(stack->top, 8);
    const unsigned setter = actual.setter;
    auto* const methods = static_cast<volatile unsigned*>(data->Payload());
    methods[0] = getter;
    methods[1] = setter;
}

Value* NativeBindingRegistry::Publish(bool tableOnStack) {
    auto* const stack = static_cast<volatile ValueStack*>(state_);
    Value* const top = stack->top;
    const Value* const table = tableOnStack ? Offset(top, 0xffffffe8u) : &state_->globals;
    TableWriteArguments arguments{state_, reinterpret_cast<unsigned>(table),
        Offset(top, 0xfffffff0u), Offset(top, 0xfffffff8u)};
    TableAccess::Set(arguments);
    // Set can call out and move top; consume from its fresh reply state.
    Value* const result = Offset(stack->top, tableOnStack ? 0xffffffe8u : 0xfffffff0u);
    stack->top = result;
    return result;
}

} // namespace nfs::lua
