#pragma once

#include <cstddef>
#include "game/lua/state/value_stack.h"

namespace nfs::lua {

struct FunctionPrototype;

// Only the common fixed header observed by the closure methods.
struct __attribute__((may_alias)) Closure {
    unsigned char unk_00[6];
    unsigned char volatile isNative;
    unsigned char volatile upvalueCount;
    unsigned char unk_08[4];

    static const char* ResolveUpvalue(ValueStack* state, int number,
                                     Value** output, int index);
};
static_assert(offsetof(Closure, isNative) == 6);
static_assert(offsetof(Closure, upvalueCount) == 7);
static_assert(sizeof(Closure) == 0xc);

// Upvalues follow this header as four-byte holder pointers.
struct __attribute__((may_alias)) LuaClosure {
    Closure header;
    FunctionPrototype* volatile prototype;
    Value environment;

    static LuaClosure* __attribute__((naked, noipa)) Create(
        ValueStack* state, int count, const Value* environment);

private:
    static LuaClosure* CreateArguments(volatile unsigned* packet);
};
static_assert(offsetof(LuaClosure, prototype) == 0xc);
static_assert(offsetof(LuaClosure, environment) == 0x10);
static_assert(sizeof(LuaClosure) == 0x18);

// Upvalues follow this header as eight-byte values, not holder pointers.
struct __attribute__((may_alias)) NativeClosure {
    Closure header;
    void* volatile function;

    static NativeClosure* __attribute__((naked, noipa)) Create(ValueStack* state, int count);
    static void __attribute__((naked, noipa)) Push(ValueStack* state, void* function, int count);
    static int __attribute__((naked, noipa)) PushUpvalues(ValueStack* state);

private:
    static NativeClosure* CreateArguments(volatile unsigned* packet);
    static void PushArguments(volatile unsigned* packet);
    static int PushUpvalueArguments(volatile unsigned* packet);
};
static_assert(offsetof(NativeClosure, function) == 0xc);
static_assert(sizeof(NativeClosure) == 0x10);

}  // namespace nfs::lua
