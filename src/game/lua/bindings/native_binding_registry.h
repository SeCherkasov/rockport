#pragma once

#include "game/lua/bindings/native_bindings.h"
#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// These views borrow the native entry's original stack words through library
// lookup/allocation callbacks. Namespace and state arrive in held registers.
struct __attribute__((may_alias)) NativeClosureBinding {
    const char* volatile name;
    volatile unsigned upvalue;
};
struct __attribute__((may_alias)) NativePropertyBinding {
    const char* volatile name;
    volatile unsigned getter;
    volatile unsigned setter;
};
static_assert(sizeof(NativeClosureBinding) == 8);
static_assert(sizeof(NativePropertyBinding) == 12);
static_assert(offsetof(NativePropertyBinding, setter) == 8);

// Installs game callbacks in named namespaces or class metatables. Each
// registration owns one closure upvalue and consumes its temporary stack pair.
class NativeBindingRegistry final {
public:
    explicit NativeBindingRegistry(ValueStack* state) : state_(state) {}

    Value* RegisterClosure(const char* space, const char* name, unsigned upvalue,
                           bindings::NativeFunction* body);
    Value* RegisterProperty(const char* owner, const char* name,
                            unsigned getter, unsigned setter,
                            bindings::NativeFunction* body);
    Value* RegisterClosure(const char* space, const NativeClosureBinding& actual,
                           bindings::NativeFunction* body);
    Value* RegisterProperty(const char* owner, const NativePropertyBinding& actual,
                            bindings::NativeFunction* body);

private:
    void PushLightUpvalue(const NativeClosureBinding& actual);
    void PushPropertyUpvalue(const NativePropertyBinding& actual);
    Value* Publish(bool tableOnStack);

    ValueStack* const state_;
};

} // namespace nfs::lua
