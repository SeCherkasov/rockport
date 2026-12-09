#pragma once

#include "core/original.h"
#include "game/math/calculation.h"
#if defined(__i386__)
#include "game/sim/registered_interface.h"
#endif
#include <cstddef>

namespace nfs::car {
struct __attribute__((may_alias)) DragsterOwnerRegistry {
    unsigned char unk_00[0x10];
    volatile unsigned registryStart;
};
struct __attribute__((may_alias)) DragsterConstructionOwner {
    unsigned unk_00;
    DragsterOwnerRegistry* volatile object;
    void* Registry() {
        DragsterOwnerRegistry* const held = object;
        return held != nullptr
            ? const_cast<unsigned*>(&held->registryStart) : nullptr;
    }
};
struct DragsterHeatSubject;
struct DragsterHeatSubjectTable {
    void* unk_00[16];
    unsigned char NFS_THISCALL (*blocked)(DragsterHeatSubject*);
};
struct __attribute__((may_alias)) DragsterHeatSubject {
    DragsterHeatSubjectTable* volatile table;
    unsigned char Blocked() { return table->blocked(this); }
};
struct DragsterHeatDriver;
struct DragsterHeatDriverTable {
    void* unk_00[8];
    DragsterHeatSubject* NFS_THISCALL (*subject)(DragsterHeatDriver*);
};
struct __attribute__((may_alias)) DragsterHeatDriver {
    DragsterHeatDriverTable* volatile table;
    void* volatile registry;
    DragsterHeatSubject* Subject() { return table->subject(this); }
};
struct DragsterHeatControl;
struct DragsterHeatControlTable {
    void* unk_00[8];
    unsigned char NFS_THISCALL (*limited)(DragsterHeatControl*);
    void* unk_24[13];
    int NFS_THISCALL (*mode)(DragsterHeatControl*);
};
struct __attribute__((may_alias)) DragsterHeatControl {
    DragsterHeatControlTable* volatile table;
    unsigned char Limited() { return table->limited(this); }
    int Mode() { return table->mode(this); }
};
struct DragsterHeatGate;
struct DragsterHeatGateTable {
    void* unk_00;
    unsigned char NFS_THISCALL (*blocked)(DragsterHeatGate*);
    unsigned char NFS_THISCALL (*pin)(DragsterHeatGate*);
};
struct __attribute__((may_alias)) DragsterHeatGate {
    DragsterHeatGateTable* volatile table;
    unsigned char Blocked() { return table->blocked(this); }
    unsigned char Pin() { return table->pin(this); }
};
#if defined(__i386__)
static_assert(offsetof(DragsterConstructionOwner, object) == 4);
#endif
#if defined(__i386__)
static_assert(offsetof(DragsterOwnerRegistry, registryStart) == 0x10);
#endif
#if defined(__i386__)
static_assert(offsetof(DragsterHeatSubjectTable, blocked) == 0x40);
#endif
#if defined(__i386__)
static_assert(offsetof(DragsterHeatDriverTable, subject) == 0x20);
#endif
#if defined(__i386__)
static_assert(offsetof(DragsterHeatDriver, registry) == 4);
#endif
#if defined(__i386__)
static_assert(offsetof(DragsterHeatControlTable, limited) == 0x20);
#endif
#if defined(__i386__)
static_assert(offsetof(DragsterHeatControlTable, mode) == 0x58);
#endif
#if defined(__i386__)
static_assert(offsetof(DragsterHeatGateTable, blocked) == 4);
#endif
#if defined(__i386__)
static_assert(offsetof(DragsterHeatGateTable, pin) == 8);
#endif
#if defined(__i386__)
static_assert(sizeof(DragsterHeatGate) == 4);
#endif
}  // namespace nfs::car
