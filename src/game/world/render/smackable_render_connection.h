#pragma once

#include <cstddef>
#include "game/sim/connection.h"
#include "game/world/collision/world_connection_reference.h"

namespace nfs::world {
struct WorldModel;

struct __attribute__((may_alias)) SmackableRenderLink {
    SmackableRenderLink* volatile next;
    SmackableRenderLink* volatile previous;
};

// Complete pooled allocation; source records and world models retain their owners.
struct __attribute__((may_alias)) SmackableRenderConnection {
    sim::SimConnection connection;
    SmackableRenderLink link;
    unsigned volatile modelName;
    void* volatile modelTree;
    WorldConnectionReference reference;
    WorldModel* volatile model;
    unsigned volatile modelTreeIndex;
    unsigned char unknown38[8];
    float extent[4];
    float matrix[16];
    unsigned unknown90;
    unsigned char unknown94[0xc];

    static SmackableRenderConnection* Initialize(void* storage, const void* seed);
    void Destroy();
    void Update();
    static void FetchData(unsigned stepBits);
    static unsigned ServicePacketSize();

private:
    struct Lifetime;
    struct Frame;
    static void ConstructStorage(void* payload);
    static void DestroyStorage(void* payload);
    static void ReleaseCredit(void* payload);
    static void ReleaseRemaining(void* payload);
    static void RunFrame(void* payload);
    static void UpdateFrame(void* payload);
    static void ReleaseFrameCredit(void* payload);
    static void ReleaseFrame(void* payload);
};
static_assert(offsetof(SmackableRenderConnection, link) == 0x10);
static_assert(offsetof(SmackableRenderConnection, modelName) == 0x18);
static_assert(offsetof(SmackableRenderConnection, modelTree) == 0x1c);
static_assert(offsetof(SmackableRenderConnection, reference) == 0x20);
static_assert(offsetof(SmackableRenderConnection, model) == 0x30);
static_assert(offsetof(SmackableRenderConnection, modelTreeIndex) == 0x34);
static_assert(offsetof(SmackableRenderConnection, extent) == 0x40);
static_assert(offsetof(SmackableRenderConnection, matrix) == 0x50);
static_assert(offsetof(SmackableRenderConnection, unknown90) == 0x90);
static_assert(sizeof(SmackableRenderConnection) == 0xa0);

}  // namespace nfs::world
