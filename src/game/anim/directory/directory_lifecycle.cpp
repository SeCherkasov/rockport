#include "game/memory/pools/pooled_list_nodes.h"
#include "game/memory/pools/slotpool_manager.h"
#include "game/anim/directory/directory.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/runtime/exit_registry.h"
#include "platform/runtime_cleanup.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned, unsigned, const char*, unsigned);
}
namespace nfs::anim {
void NFS_THISCALL DrainRing_44d700(void*);
namespace {
bool Suspended() {
    if (*reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_009260D8)) != 0) return true;
    return *reinterpret_cast<const volatile unsigned char*>(NFS_AT(data_0090D9EC)) != 0;
}
void Drain(DirectoryLink& head, DirectoryLink* node) {
    while (node != &head) {
        DirectoryLink* const next = node->next;
        DirectoryLink* const previous = node->previous;
        previous->next = next;
        next->previous = previous;
        memory::PooledListNodes::Release(node);
        node = head.next;
    }
}
using Clear = void NFS_THISCALL(void*);
struct Lifetime { WorldAnimInstanceDirectory* directory; volatile int stage; };
void ReleaseRemaining(void* payload) {
    auto& life = *static_cast<Lifetime*>(payload);
    auto& directory = *life.directory;
    // The five native unwind actions run in reverse member order.
    while (life.stage >= 0) {
        const int current = life.stage;
        life.stage = current - 1;
        switch (current) {
        case 4: Named<Clear>(&DrainRing_44d700)(&directory.activeInstances); break;
        case 3: Drain(directory.unknown3c, directory.unknown3c.next); break;
        case 2: Drain(directory.instances, directory.instances.next); break;
        case 1: CodeAt<Clear>(0x0044c180u)(&directory.treeDefinitions); break;
        case 0: Drain(directory.loadedPayloads, directory.loadedPayloads.next); break;
        }
    }
}
void DestroyDirectory(void* payload) {
    auto& life = *static_cast<Lifetime*>(payload);
    auto& directory = *life.directory;
    life.stage = 4;
    directory.Deinitialize(1, 0);
    life.stage = 3;
    Named<Clear>(&DrainRing_44d700)(&directory.activeInstances);
    DirectoryLink* node = directory.unknown3c.next;
    life.stage = 2;
    Drain(directory.unknown3c, node);
    node = directory.instances.next;
    life.stage = 1;
    Drain(directory.instances, node);
    life.stage = 0;
    CodeAt<Clear>(0x0044c180u)(&directory.treeDefinitions);
    node = directory.loadedPayloads.next;
    life.stage = -1;
    Drain(directory.loadedPayloads, node);
}
}  // namespace

alignas(16) constinit WorldAnimInstanceDirectory detail::worldAnimDirectory{};

void ReleaseSharedWorldAnimInstanceDirectory() {
    WorldAnimInstanceDirectory::Shared().Destroy();
}

// Startup slot 0x008EA148 initializes the fixed directory before registering cleanup.
int InitializeSharedWorldAnimInstanceDirectory() {
    WorldAnimInstanceDirectory::Shared().Initialize();
    return runtime::ExitRegistry::RegisterAtExit(ReleaseSharedWorldAnimInstanceDirectory);
}

WorldAnimInstanceDirectory* WorldAnimInstanceDirectory::Initialize() {
    DirectoryLink* const rings[] = {&loadedPayloads, &treeDefinitions, &instances, &unknown3c, &activeInstances};
    for (DirectoryLink* head : rings) {
        head->next = head;
        head->previous = head;
    }
    poolsReady = 0;
    deinitializing = 0;
    return this;
}
void WorldAnimInstanceDirectory::Destroy() {
    Lifetime life{this, -1};
    platform::RunWithRuntimeCleanup(DestroyDirectory, ReleaseRemaining, &life);
}
void WorldAnimInstanceDirectory::InitializePools() {
    if (Suspended() || poolsReady != 0 || deinitializing != 0) return;
    controlScenarios.Initialize();
    poolsReady = 1;
    auto* const open = Named<decltype(memory::OpenNamedPool_4662e0)>(&memory::OpenNamedPool_4662e0);
    pools[0] = open(0x24, 0xd5, reinterpret_cast<const char*>(NFS_AT(rdata_00893964)), 0);
    pools[1] = open(0x2c, 0x42, reinterpret_cast<const char*>(NFS_AT(rdata_00893944)), 0);
    pools[2] = open(0x58, 0x27, reinterpret_cast<const char*>(NFS_AT(rdata_00893920)), 0);
    pools[3] = open(0x74, 0x95, reinterpret_cast<const char*>(NFS_AT(rdata_00893908)), 0);
    pools[4] = open(0x10, 0x42, reinterpret_cast<const char*>(NFS_AT(rdata_008938E0, 8)), 0);
}
void WorldAnimInstanceDirectory::Deinitialize(unsigned char release, unsigned char keepEntries) {
    const volatile unsigned words[] = {release, keepEntries};
    DeinitializeArguments(words);
}
void WorldAnimInstanceDirectory::DeinitializeArguments(const volatile unsigned* words) {
    if (Suspended() || *reinterpret_cast<const volatile unsigned char*>(words) == 0) return;
    deinitializing = 1;
    controlScenarios.Clear();
    const unsigned char keep = *reinterpret_cast<const volatile unsigned char*>(words + 1);
    if (keep == 0) {
        RemoveTreeDefinitions();
        RemoveAllInstanceEntries();
    }
    const unsigned poolOrder[] = {3u, 0u, 2u, 1u, 4u};
    for (unsigned index : poolOrder) {
        void* const pool = pools[index];
        if (pool != nullptr) {
            ::nfs::memory::SlotPoolManager::DestroyCurrent(pool);
            pools[index] = nullptr;
        }
    }
    poolsReady = 0;
    deinitializing = 0;
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x00884b40, nfs::anim::InitializeSharedWorldAnimInstanceDirectory);
NFS_DIAGNOSTIC_CODE(0x00884b40, nfs::anim::InitializeSharedWorldAnimInstanceDirectory);
NFS_BIND_CODE(0x0088dfb0, nfs::anim::ReleaseSharedWorldAnimInstanceDirectory);
NFS_DIAGNOSTIC_CODE(0x0088dfb0, nfs::anim::ReleaseSharedWorldAnimInstanceDirectory);
