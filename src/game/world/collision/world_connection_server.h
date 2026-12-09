#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::world {

// Observed server prefix: its ID map starts at +4, with the end node at +8.
struct __attribute__((may_alias)) WorldConnectionServer {
    unsigned volatile table;
    unsigned unknown04;
    void* volatile end;
    unsigned volatile count;

    static WorldConnectionServer* Current();
    static unsigned NFS_THISCALL CurrentFrameEntry(const WorldConnectionServer*);
    static void InitializeServices();
    static void ShutdownServices();
    void Destroy();
    void* Acquire(unsigned id);
    void Release(unsigned id);

private:
    friend struct WorldConnectionServerEntries;
    struct Initialization;
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static WorldConnectionServer* publishedServer_;
#endif
    static WorldConnectionServer*& SharedServer() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return publishedServer_;
#else
        return *reinterpret_cast<WorldConnectionServer**>(0x009b3888u);
#endif
    }
    static void ConstructServices(void* payload);
    static void ReleaseUnpublished(void* payload);
    void* AcquireArgument(const unsigned& id);
    void ReleaseArgument(unsigned& id);
};
static_assert(offsetof(WorldConnectionServer, table) == 0);
static_assert(offsetof(WorldConnectionServer, end) == 8);
static_assert(offsetof(WorldConnectionServer, count) == 0xc);
static_assert(sizeof(WorldConnectionServer) == 0x10);

}  // namespace nfs::world
