#pragma once

#include <cstddef>
#include "game/sim/connection.h"

namespace nfs::world {
struct WorldConnectionRecord;
struct __attribute__((may_alias)) WorldBodyLink {
    WorldBodyLink* volatile next;
    WorldBodyLink* volatile previous;
};

// The complete 0x20-byte body connection allocation, not the larger effect owner.
struct __attribute__((may_alias)) WorldBodyConnection {
    sim::SimConnection connection;
    WorldBodyLink link;
    unsigned volatile id;
    WorldConnectionRecord* volatile record;

    static WorldBodyConnection* Initialize(void* storage, const void* seed);
    void Destroy();
    void Update(float step);
    void UpdateEncoded(unsigned stepBits);
    static void FetchData(unsigned stepBits);

private:
    friend struct WorldBodyConnectionEntries;
    struct Lifetime;
    struct Frame;
    static void ConstructStorage(void* payload);
    static void DestroyStorage(void* payload);
    static void ReleaseBase(void* payload);
    static void UpdateFrame(void* payload);
    static void ReleaseRequest(void* payload);
    void UpdateArgument(const volatile float& step);
    static void FetchArgument(const volatile unsigned& stepBits);
};
static_assert(offsetof(WorldBodyConnection, connection) == 0);
static_assert(offsetof(WorldBodyConnection, link) == 0x10);
static_assert(offsetof(WorldBodyConnection, id) == 0x18);
static_assert(offsetof(WorldBodyConnection, record) == 0x1c);
static_assert(sizeof(WorldBodyConnection) == 0x20);
}  // namespace nfs::world
