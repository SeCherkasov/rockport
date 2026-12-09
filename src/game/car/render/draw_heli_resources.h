#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/car/render/draw_vehicle_resources.h"
#include "game/sim/effect.h"
#include "game/attrib/collections/collection_handle.h"

namespace nfs::car {
struct DrawHeliLifetime;

// Borrowed storage owned by the pooled DrawHeli behaviour (0x10c bytes).
// The legacy OnTask view is intentionally unchanged.
struct __attribute__((may_alias)) DrawHeliResources {
    DrawVehicleResources vehicle;
    void* volatile service;
    sim::SimEffect downwash;
    attrib::CollectionHandle effects;
    void* volatile task;
    unsigned char volatile unk_f8;
    unsigned char unk_f9[3];
    unsigned volatile unk_fc;
    void* volatile target;
    void* volatile motion;
    void* volatile state;

    static void* NFS_THISCALL Initialize(void* storage, void* parameters);
    static void NFS_THISCALL Destroy(void* storage);
    static void* NFS_THISCALL Delete(void* storage, unsigned flags);

private:
    static void* InitializeIncoming(void* storage, volatile unsigned* incoming);
    static void Build(void* payload);
    static void Shutdown(void* payload);
    static void ReleaseOne(void* payload);
    static void ReleaseRemaining(void* payload);
    void InstallClassTables();
    void InitializeEffectAndDescriptor(DrawHeliLifetime& lifetime);
    void OpenTaskAndService(DrawHeliLifetime& lifetime);
    void ResolveInterfaces();
};
static_assert(offsetof(DrawHeliResources, service) == 0x84);
static_assert(offsetof(DrawHeliResources, downwash) == 0x88);
static_assert(offsetof(DrawHeliResources, effects) == 0xe0);
static_assert(offsetof(DrawHeliResources, task) == 0xf4);
static_assert(offsetof(DrawHeliResources, unk_f8) == 0xf8);
static_assert(offsetof(DrawHeliResources, unk_fc) == 0xfc);
static_assert(offsetof(DrawHeliResources, target) == 0x100);
static_assert(offsetof(DrawHeliResources, motion) == 0x104);
static_assert(offsetof(DrawHeliResources, state) == 0x108);
static_assert(sizeof(DrawHeliResources) == 0x10c);
}  // namespace nfs::car
