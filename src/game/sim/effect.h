#pragma once

#include <cstddef>
#include "game/sim/registered_interface.h"
#include "game/sim/interface_registry.h"

namespace nfs::sim {
struct EffectEntries;
struct __attribute__((may_alias)) EffectRequest;
struct __attribute__((may_alias)) EffectRequestTable {
    void* unknown00;
    using CancelEntry = void NFS_THISCALL(EffectRequest*);
    CancelEntry* volatile cancel;
};
struct __attribute__((may_alias)) EffectRequest {
    EffectRequestTable* volatile table;
    unsigned unknown04;
    unsigned unknown08;
    unsigned char volatile closed;
    void Cancel(bool captureTableFirst);
};
// Coordinate words retain their bit patterns, including signalling values.
struct __attribute__((may_alias)) EffectWords {
    unsigned volatile x;
    unsigned volatile y;
    unsigned volatile z;
};
struct __attribute__((may_alias)) EffectSnapshot {
    unsigned unknown00;
    EffectWords origin;
    unsigned char flag;
    unsigned char unknown11[3];
    EffectWords heading;
};
// An effect owns its registry and one cancellable request. Ring links at
// +0x18 are managed by the enclosing collection, outside the base lifetime.
struct __attribute__((may_alias)) SimEffect {
    RegisteredInterface link;
    InterfaceRegistry registry;
    void* ringNext;
    void* ringPrevious;
    EffectWords origin;
    unsigned volatile unknown2c;
    EffectWords heading;
    EffectRequest* volatile request;
    unsigned volatile kind;
    unsigned volatile channel;
    void* volatile subject;
    unsigned char volatile spent;
    unsigned char volatile flag;
    unsigned char unknown4e[2];
    void* volatile source;
    unsigned volatile variant;

    static SimEffect* Initialize(void* storage, void* source, unsigned kind);
    void Destroy();
    void Stop();
    void Set(void* subject, const void* origin, const void* heading,
             unsigned channel, unsigned char flag, unsigned variant);
    bool PublishIfMatching(unsigned key, void* output) const;
    static void Fire(void* collection, const void* origin, const void* heading,
                     void* source, void* subjectCollection,
                     void* contextCollection, void* found);
    static void NFS_THISCALL ReleaseStorage(void* storage);

private:
    friend struct EffectEntries;
    SimEffect* InitializeArguments(volatile unsigned* arguments);
    void SetArguments(volatile unsigned* arguments);
    static void FireArguments(volatile unsigned* arguments);
};
static_assert(sizeof(EffectWords) == 12);
static_assert(offsetof(EffectSnapshot, origin) == 4);
static_assert(offsetof(EffectSnapshot, flag) == 0x10);
static_assert(offsetof(EffectSnapshot, heading) == 0x14);
static_assert(offsetof(EffectRequest, closed) == 0xc);
static_assert(offsetof(SimEffect, registry) == 8);
static_assert(offsetof(SimEffect, origin) == 0x20);
static_assert(offsetof(SimEffect, heading) == 0x30);
static_assert(offsetof(SimEffect, request) == 0x3c);
static_assert(offsetof(SimEffect, kind) == 0x40);
static_assert(offsetof(SimEffect, channel) == 0x44);
static_assert(offsetof(SimEffect, subject) == 0x48);
static_assert(offsetof(SimEffect, spent) == 0x4c);
static_assert(offsetof(SimEffect, flag) == 0x4d);
static_assert(offsetof(SimEffect, source) == 0x50);
static_assert(offsetof(SimEffect, variant) == 0x54);
static_assert(sizeof(SimEffect) == 0x58);
}  // namespace nfs::sim
