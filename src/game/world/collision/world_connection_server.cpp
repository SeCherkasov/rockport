#include "game/world/collision/world_connection_server.h"
#include "game/world/collision/world_connection_record.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/pools/fast_memory.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
namespace {
using ConnectionRecord = WorldConnectionRecord;
struct __attribute__((may_alias)) ConnectionNode {
    unsigned char unknown00[0x10];
    ConnectionRecord* volatile record;
};
static_assert(offsetof(ConnectionRecord, references) == 0x64);
static_assert(offsetof(ConnectionNode, record) == 0x10);

void* IdMap(WorldConnectionServer* server) {
    return static_cast<unsigned char*>(static_cast<void*>(server)) + 4u;
}
ConnectionNode* Find(void* map, const unsigned& id) {
    void* node;
    using FindId = void NFS_THISCALL(void*, void**, const unsigned*);
    CodeAt<FindId>(0x0077c5b0u)(map, &node, &id);
    return static_cast<ConnectionNode*>(node);
}
}  // namespace

// This virtual reply ignores its object and returns the current render stamp.
__attribute__((naked, noipa))
unsigned NFS_THISCALL WorldConnectionServer::CurrentFrameEntry(const WorldConnectionServer*) {
    asm volatile("movl " NFS_ASM_AT(bss_00982B78, +0x0, 0x00982b78) ",%%eax\n\tret" ::: "eax", "memory");
}

WorldConnectionServer* WorldConnectionServer::Current() {
    return static_cast<WorldConnectionServer* volatile&>(SharedServer());
}

void* WorldConnectionServer::Acquire(unsigned id) {
    return AcquireArgument(id);
}

void* WorldConnectionServer::AcquireArgument(const unsigned& id) {
    void* const map = IdMap(this);
    ConnectionNode* const found = Find(map, id);
    if (found != static_cast<volatile WorldConnectionServer*>(Opaque(this))->end) {
        ConnectionRecord* const held = found->record;
        held->references = held->references + 1u;
        // Native reloads the node's value after writing the reference count.
        return found->record;
    }
    void* const block = memory::FastMem::Global().Allocate(0x70u, nullptr);
    void* record = nullptr;
    if (block != nullptr)
        record = static_cast<WorldConnectionRecord*>(block)->Initialize();
    using Index = void** NFS_THISCALL(void*, const unsigned*);
    // Reuse the actual ID cell, which intervening callbacks can observe.
    *CodeAt<Index>(0x007835e0u)(map, &id) = record;
    return record;
}

void WorldConnectionServer::Release(unsigned id) {
    ReleaseArgument(id);
}

void WorldConnectionServer::ReleaseArgument(unsigned& id) {
    void* const map = IdMap(this);
    ConnectionNode* const found = Find(map, id);
    ConnectionRecord* const held = found->record;
    held->references = held->references - 1u;
    ConnectionRecord* const record = found->record;
    if (record->references != 0u) return;
    if (record != nullptr) memory::FastMem::Global().Free(record, 0x70u, nullptr);
    using Erase = void NFS_THISCALL(void*, void**, void*);
    // At 781e50 the erase result overwrites the original E+4 ID argument.
    CodeAt<Erase>(0x00780600u)(map, reinterpret_cast<void**>(&id), found);
}

struct WorldConnectionServerEntries {
    static void* Acquire(WorldConnectionServer* server, const unsigned& id) {
        return server->AcquireArgument(id);
    }
    static void Release(WorldConnectionServer* server, unsigned& id) {
        server->ReleaseArgument(id);
    }
};

__attribute__((naked)) void* NFS_THISCALL LockId_784ec0(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&WorldConnectionServerEntries::Acquire));
}
__attribute__((naked)) void NFS_THISCALL UnlockID_781e10(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&WorldConnectionServerEntries::Release));
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00784ec0, nfs::world::LockId_784ec0);
NFS_DIAGNOSTIC_CODE(0x00784ec0, nfs::world::LockId_784ec0);
NFS_BIND_CODE(0x00781e10, nfs::world::UnlockID_781e10);
NFS_DIAGNOSTIC_CODE(0x00781e10, nfs::world::UnlockID_781e10);
NFS_BIND_CODE(0x00786930, nfs::world::WorldConnectionServer::CurrentFrameEntry);
NFS_DIAGNOSTIC_CODE(0x00786930, nfs::world::WorldConnectionServer::CurrentFrameEntry);
