#pragma once

#include "game/sim/connection.h"
#include "game/world/collision/world_connection_reference.h"

#include <cstddef>

namespace nfs::world {
struct WorldModel;

struct __attribute__((may_alias)) VehicleFragmentConnection {
    sim::SimConnection connection;
    struct Link {
        void* volatile next;
        void* volatile previous;
    } link;
    WorldConnectionReference reference;
    void* volatile ownerSource;
    int partColumn;
    void* volatile partKey;
    unsigned volatile resolvedPart;
    WorldModel* volatile model;
    unsigned char unknown3c[4];
    float localTransform[16];
    float worldTransform[16];
    void* volatile replacementTable;
    void* volatile extraData;
    unsigned char unknownc8[8];

    static VehicleFragmentConnection* Initialize(void* storage, const void* seed);
    void Destroy();
    void Update();
    void UpdateModel();
    static void FetchData(unsigned stepBits);
    static unsigned ServicePacketSize();

private:
    friend struct VehicleFragmentConnectionEntries;
    struct Lifetime;
    struct Frame;
    struct ModelFrame;
    static void ConstructStorage(void* payload);
    static void DestroyStorage(void* payload);
    static void ReleaseCredit(void* payload);
    static void ReleaseRemaining(void* payload);
    static void RunFrame(void* payload);
    static void UpdateFrame(void* payload);
    static void ReleaseFrame(void* payload);
    static void RunModelFrame(void* payload);
    static void UpdateModelFrame(void* payload);
    static void ReleaseModelFrame(void* payload);
};
static_assert(offsetof(VehicleFragmentConnection, link) == 0x10);
static_assert(offsetof(VehicleFragmentConnection, reference) == 0x18);
static_assert(offsetof(VehicleFragmentConnection, ownerSource) == 0x28);
static_assert(offsetof(VehicleFragmentConnection, partColumn) == 0x2c);
static_assert(offsetof(VehicleFragmentConnection, partKey) == 0x30);
static_assert(offsetof(VehicleFragmentConnection, resolvedPart) == 0x34);
static_assert(offsetof(VehicleFragmentConnection, model) == 0x38);
static_assert(offsetof(VehicleFragmentConnection, localTransform) == 0x40);
static_assert(offsetof(VehicleFragmentConnection, worldTransform) == 0x80);
static_assert(offsetof(VehicleFragmentConnection, replacementTable) == 0xc0);
static_assert(offsetof(VehicleFragmentConnection, extraData) == 0xc4);
static_assert(sizeof(VehicleFragmentConnection) == 0xd0);
}  // namespace nfs::world
