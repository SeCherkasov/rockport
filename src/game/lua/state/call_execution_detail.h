#pragma once

#include "game/lua/state/call_execution.h"

namespace nfs::lua::call_execution {

struct __attribute__((may_alias)) Frame {
    Value* volatile base;
    Value* volatile top;
    unsigned volatile status;
    const unsigned* volatile savedPC;
    unsigned char unk_10[8];
};
struct __attribute__((may_alias)) State {
    unsigned char unk_00[8];
    Value* volatile top;
    Value* volatile base;
    unsigned unk_10;
    Frame* volatile current;
    unsigned char unk_18[0x10];
    Frame* volatile first;
    unsigned short unk_2c;
    unsigned short volatile callDepth;
};
struct __attribute__((may_alias)) IncomingCall {
    ValueStack* volatile state;
    Value* volatile function;
    int volatile wanted;
};
static_assert(sizeof(Frame) == 0x18);
static_assert(offsetof(Frame, savedPC) == 0xc);
static_assert(offsetof(State, current) == 0x14);
static_assert(offsetof(State, first) == 0x28);
static_assert(offsetof(State, callDepth) == 0x2e);
static_assert(sizeof(IncomingCall) == 12);
static_assert(offsetof(IncomingCall, wanted) == 8);

inline State& View(ValueStack* state) { return *reinterpret_cast<State*>(state); }
template<class T> T* Offset(T* value, unsigned bytes) {
    return reinterpret_cast<T*>(reinterpret_cast<unsigned>(value) + bytes);
}

}  // namespace nfs::lua::call_execution
