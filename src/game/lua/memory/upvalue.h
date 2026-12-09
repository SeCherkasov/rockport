#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Open nodes watch a stack value; closing redirects value to closed below.
struct __attribute__((may_alias)) Upvalue {
    Upvalue* volatile next;
    unsigned char volatile kind;
    unsigned char volatile mark;
    unsigned char unk_06[2];
    Value* volatile value;
    volatile Value closed;
};
static_assert(offsetof(Upvalue, next) == 0);
static_assert(offsetof(Upvalue, kind) == 4);
static_assert(offsetof(Upvalue, mark) == 5);
static_assert(offsetof(Upvalue, value) == 8);
static_assert(offsetof(Upvalue, closed) == 0xc);
static_assert(sizeof(Upvalue) == 0x14);

// A view of the thread's descending list, not ownership of the thread itself.
struct __attribute__((may_alias)) OpenUpvalues {
    unsigned char unk_00[0x48];
    Upvalue* volatile head;

    static Upvalue* FindOrCreate(ValueStack* state, Value* slot);
    static void __attribute__((naked, noipa)) CloseAbove(
        ValueStack* state, const Value* mark);

private:
    static OpenUpvalues& Of(ValueStack* state);
    static void CloseArguments(volatile unsigned* packet);
};
static_assert(offsetof(OpenUpvalues, head) == 0x48);

}  // namespace nfs::lua
