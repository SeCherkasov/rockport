#pragma once

#include "game/sim/interface_registry.h"

#include <cstddef>

namespace nfs::message {

struct EventObject {
    unsigned vtable;
    sim::InterfaceRegistry* interfaces;
    sim::InterfaceRegistry interfaceStorage;
    unsigned kind;
    unsigned payload;
    unsigned handler;
    unsigned char luaStackUsed;
    unsigned char unk_25[3];
    void* luaState;
    void* listener;
    unsigned unk_30;

    static EventObject* Construct(void* storage, unsigned kind, unsigned payload,
                                  unsigned handler);
    void Release();
    void Post();

    // Posts a stack event and retires it on normal return or native unwind.
    static void Post(unsigned kind, unsigned payload, unsigned handler);
};

static_assert(offsetof(EventObject, vtable) == 0x00);
static_assert(offsetof(EventObject, interfaces) == 0x04);
static_assert(offsetof(EventObject, interfaceStorage) == 0x08);
static_assert(offsetof(EventObject, kind) == 0x18);
static_assert(offsetof(EventObject, payload) == 0x1c);
static_assert(offsetof(EventObject, handler) == 0x20);
static_assert(offsetof(EventObject, luaStackUsed) == 0x24);
static_assert(offsetof(EventObject, luaState) == 0x28);
static_assert(offsetof(EventObject, listener) == 0x2c);
static_assert(offsetof(EventObject, unk_30) == 0x30);
static_assert(sizeof(EventObject) == 0x34);

}  // namespace nfs::message
