#pragma once

#include "game/lua/state/coroutine.h"

namespace nfs::lua::coroutine {

struct __attribute__((may_alias)) Frame {
    Value* volatile base;
    unsigned unk_04;
    unsigned volatile status;
    unsigned char unk_0c[0xc];
};
struct __attribute__((may_alias)) State {
    unsigned char unk_00[8];
    Value* volatile top;
    Value* volatile base;
    unsigned unk_10;
    Frame* volatile current;
    Value* volatile limit;
    unsigned char unk_1c[0xc];
    Frame* volatile first;
    unsigned short unk_2c;
    unsigned short volatile callDepth;
    unsigned char unk_30;
    unsigned char volatile allowHook;
};
// Yield reuses its original state cell for the saved frame pointer.
struct __attribute__((may_alias)) Incoming {
    unsigned volatile stateOrFrame;
    int volatile count;
};
static_assert(sizeof(Frame) == 0x18);
static_assert(offsetof(Frame, status) == 8);
static_assert(offsetof(State, current) == 0x14);
static_assert(offsetof(State, limit) == 0x18);
static_assert(offsetof(State, first) == 0x28);
static_assert(offsetof(State, callDepth) == 0x2e);
static_assert(offsetof(State, allowHook) == 0x31);
static_assert(sizeof(Incoming) == 8);

inline State& View(ValueStack* state) { return *reinterpret_cast<State*>(state); }
inline unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
inline int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }
template<class T> T* Offset(T* pointer, unsigned bytes) {
    return reinterpret_cast<T*>(reinterpret_cast<unsigned>(pointer) + bytes);
}

}  // namespace nfs::lua::coroutine
