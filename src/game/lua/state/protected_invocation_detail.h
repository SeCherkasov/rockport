#pragma once

#include "game/lua/state/protected_invocation.h"

namespace nfs::lua::protected_invocation {
struct __attribute__((may_alias)) StackCall {
    Value* volatile function;
    int volatile results;
};
struct __attribute__((may_alias)) HostCall {
    void* volatile function;
    void* volatile data;
};
struct __attribute__((may_alias)) State {
    unsigned char unk_00[8];
    Value* volatile top;
    Value* volatile base;
    unsigned char unk_10[8];
    Value* volatile limit;
    Value* volatile values;
};
struct __attribute__((may_alias)) CallIncoming {
    ValueStack* volatile state;
    int volatile arguments;
    int volatile results;
    int volatile handler;
};
struct __attribute__((may_alias)) HostIncoming {
    ValueStack* volatile state;
    void* volatile function;
    void* volatile data;
};
struct __attribute__((may_alias)) CallbackIncoming {
    ValueStack* volatile state;
    void* volatile record;
};
static_assert(sizeof(StackCall) == 8);
static_assert(sizeof(HostCall) == 8);
static_assert(offsetof(State, limit) == 0x18);
static_assert(offsetof(State, values) == 0x1c);
static_assert(sizeof(CallIncoming) == 16);
static_assert(sizeof(HostIncoming) == 12);
static_assert(sizeof(CallbackIncoming) == 8);
inline State& View(ValueStack* state) { return *reinterpret_cast<State*>(state); }
inline unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
inline int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }
template<class T> T* Offset(T* pointer, unsigned bytes) {
    return reinterpret_cast<T*>(Bits(pointer) + bytes);
}
}  // namespace nfs::lua::protected_invocation
