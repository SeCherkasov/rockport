#pragma once

#include "game/lua/state/protected_calls.h"
#include "platform/native_jump.h"

namespace nfs::lua::protected_calls {
struct __attribute__((may_alias)) Frame {
    Value* volatile base;
    unsigned char unk_04[0x14];
};
struct __attribute__((may_alias)) JumpRecord {
    JumpRecord* previous;
    platform::NativeJumpContext context;
    int volatile status;
};
struct __attribute__((may_alias)) State {
    unsigned char unk_00[8];
    Value* volatile top;
    Value* volatile base;
    unsigned unk_10;
    Frame* volatile current;
    Value* volatile limit;
    Value* volatile values;
    unsigned volatile valueCount;
    unsigned unk_24;
    Frame* volatile first;
    unsigned short volatile frameCapacity;
    unsigned short volatile callDepth;
    unsigned char unk_30;
    unsigned char volatile allowHook;
    unsigned char unk_32[0x1e];
    JumpRecord* volatile errorJump;
    int volatile errorFunction;
};
struct __attribute__((may_alias)) Incoming {
    unsigned volatile stateOrHook;
    ProtectedCalls::Callback* volatile callback;
    void* volatile data;
    int volatile oldTop;
    int volatile handler;
};
static_assert(sizeof(Frame) == 0x18);
static_assert(sizeof(JumpRecord) == 0x48);
static_assert(offsetof(JumpRecord, context) == 4);
static_assert(offsetof(JumpRecord, status) == 0x44);
static_assert(offsetof(State, current) == 0x14);
static_assert(offsetof(State, values) == 0x1c);
static_assert(offsetof(State, first) == 0x28);
static_assert(offsetof(State, frameCapacity) == 0x2c);
static_assert(offsetof(State, callDepth) == 0x2e);
static_assert(offsetof(State, allowHook) == 0x31);
static_assert(offsetof(State, errorJump) == 0x50);
static_assert(offsetof(State, errorFunction) == 0x54);
static_assert(sizeof(Incoming) == 20);
inline State& View(ValueStack* state) { return *reinterpret_cast<State*>(state); }
inline unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
inline int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }
template<class T> T* Offset(T* pointer, unsigned bytes) {
    return reinterpret_cast<T*>(Bits(pointer) + bytes);
}
}  // namespace nfs::lua::protected_calls
