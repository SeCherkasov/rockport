#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// The payload follows this header; the allocation includes payloadSize bytes.
struct __attribute__((may_alias)) UserData {
    UserData* volatile next;
    unsigned char volatile kind;
    unsigned char volatile mark;
    unsigned char unk_06[2];
    void* volatile metatable;
    unsigned volatile payloadSize;

    static UserData* Create(ValueStack* state, unsigned size);
    void* Payload() { return reinterpret_cast<unsigned char*>(this) + 0x10; }
};
static_assert(offsetof(UserData, next) == 0);
static_assert(offsetof(UserData, kind) == 4);
static_assert(offsetof(UserData, mark) == 5);
static_assert(offsetof(UserData, metatable) == 8);
static_assert(offsetof(UserData, payloadSize) == 0xc);
static_assert(sizeof(UserData) == 0x10);

}  // namespace nfs::lua
