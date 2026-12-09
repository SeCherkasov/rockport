#pragma once

#include "game/lua/state/call_preparation.h"
#include "game/lua/state/call_frame_storage.h"

namespace nfs::lua {

namespace call_preparation {

// Preparation reads the saved program counter as well as the return-facing fields.
struct __attribute__((may_alias)) PreparedFrame {
    Value* volatile base;
    Value* volatile top;
    unsigned volatile status;
    const unsigned* volatile savedPC;
    unsigned unk_10;
    unsigned volatile tailCalls;
};
struct __attribute__((may_alias)) State {
    unsigned char unk_00[8];
    Value* volatile top;
    Value* volatile base;
    void* volatile shared;
    PreparedFrame* volatile current;
    Value* volatile limit;
    Value* volatile stack;
    unsigned unk_20;
    PreparedFrame* volatile end;
    unsigned unk_28;
    unsigned short volatile frameCapacity;
    unsigned char unk_2e[2];
    unsigned char volatile hookMask;
};
struct __attribute__((may_alias)) Prototype {
    unsigned char unk_00[0xc];
    const unsigned* volatile code;
    unsigned char unk_10[0x35];
    unsigned char volatile fixed;
    unsigned char volatile varargs;
    unsigned char volatile stackSlots;
};
struct __attribute__((may_alias)) Closure {
    unsigned char unk_00[6];
    unsigned char volatile isNative;
    unsigned char unk_07[5];
    Prototype* volatile prototype;
};
static_assert(sizeof(PreparedFrame) == 0x18);
static_assert(offsetof(State, current) == 0x14);
static_assert(offsetof(State, end) == 0x24);
static_assert(offsetof(State, frameCapacity) == 0x2c);
static_assert(offsetof(State, hookMask) == 0x30);
static_assert(offsetof(Prototype, fixed) == 0x45);
static_assert(offsetof(Prototype, stackSlots) == 0x47);
static_assert(offsetof(Closure, prototype) == 0xc);

inline State& View(ValueStack* state) { return *reinterpret_cast<State*>(state); }
inline volatile Value& Cell(Value* value) { return *value; }
inline unsigned Bits(const void* value) { return reinterpret_cast<unsigned>(value); }
inline int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
template<class T> T* Offset(T* value, unsigned bytes) {
    return reinterpret_cast<T*>(Bits(value) + bytes);
}
inline unsigned Distance(const void* end, const void* begin) {
    return Bits(end) - Bits(begin);
}
inline int Available(State& state) {
    Value* const limit = state.limit;
    Value* const top = state.top;
    return Signed(Distance(limit, top));
}

}  // namespace call_preparation
}  // namespace nfs::lua
