#include "game/sim/activity_type_names.h"
#include "game/memory/pools/fast_memory.h"
#include "game/world/roads/path_finder.h"
#include "game/world/roads/path_finder_publication.h"
#include "game/sim/tasks/simtask.h"
#include "game/memory/pools/slotpool_manager.h"
#include "game/containers/intrusive_list_disposal.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/activity.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned, unsigned, const char*, unsigned);
}
namespace nfs::world {

constinit PathFinderPublication pathFinderPublication{};

namespace {

unsigned OpenSearchPools(volatile int& stage) {
    unsigned key;
    // 773D5F arms the ring with the first pool's arguments already pending.
    // Each pool result is published between the next call's pushes and CALL.
    asm volatile(
        "pushl $0\n\tpushl %[nodeName]\n\tpushl $0xc00\n\tpushl $0x14\n\t"
        "movl $1, (%%ebx)\n\tcall %P[open]\n\t"
        "pushl $0\n\tpushl %[searchName]\n\tpushl $0x10\n\tpushl $0x54\n\t"
        "movl %%eax, %[nodes]\n\tcall %P[open]\n\t"
        "pushl %[vehicleName]\n\tmovl %%eax, %[searches]\n\t"
        "call %P[hash]\n\taddl $0x24, %%esp"
        : "=a"(key), [nodes] "=m"(kPathFinderNodePool.VolatileRef()),
          [searches] "=m"(kPathFinderSearchPool.VolatileRef())
        : "b"(&stage), [open] "i"(&memory::OpenNamedPool_4662e0),
          [hash] "i"(&nfs::HashString), [nodeName] "i"(NFS_AT(rdata_008B5C3C)),
          [searchName] "i"(NFS_AT(rdata_008B5C28)),
          [vehicleName] "i"(NFS_AT(rdata_00892BB8))
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return key;
}
void PublishTask(PathFinder* owner, void* task) {
    // The label boundary is cdecl over two ignored words in this call site.
    // 773DAF publishes the token only after both words have become pending.
    asm volatile("pushl %[name]\n\tpushl %%eax\n\tmovl %%eax, 0x48(%%esi)\n\t"
                 "call %P[label]\n\taddl $8, %%esp"
                 : "+a"(task)
                 : "S"(owner), [name] "i"(NFS_AT(pathFinderActivityName)), [label] "i"(&sim::SimTask::IgnoreDebugLabel)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void* CloseSearchPools(PathFinder* owner) {
    void* task;
    // Both cdecl pool words remain pending through global resets and the
    // late token read at 773E71. The second pool is borrowed after close1.
    asm volatile(
        "movl %[searches], %%eax\n\tpushl %%eax\n\tcall %P[close]\n\t"
        "movl %[nodes], %%ecx\n\tpushl %%ecx\n\tcall %P[close]\n\t"
        "xorl %%ebx, %%ebx\n\tmovl %%ebx, %[searches]\n\t"
        "movl %%ebx, %[nodes]\n\tmovl 0x48(%%esi), %%edx\n\taddl $8, %%esp"
        : "=d"(task), [searches] "+m"(kPathFinderSearchPool.VolatileRef()),
          [nodes] "+m"(kPathFinderNodePool.VolatileRef())
        : "S"(owner), [close] "i"(&::nfs::memory::SlotPoolManager::DestroyCurrentNative)
        : "eax", "ecx", "ebx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return task;
}
}  // namespace

struct PathFinder::Lifetime {
    PathFinder* owner;
    volatile int stage;
};
struct PathFinder::FactoryLifetime {
    void* volatile allocation;
    PathFinder* result;
    volatile bool allocationArmed;
};

void PathFinder::RestoreInterfaces() {
    auto& owner = *static_cast<volatile PathFinder*>(this);
    owner.field_0 = NFS_AT(rdata_008B5C50, 0x38);
    owner.field_8 = NFS_AT(rdata_008B5C50, 0x30);
    owner.field_2c = NFS_AT(rdata_008B5C50, 0x1c);
    owner.field_38 = NFS_AT(rdata_008B5C50);
}
void PathFinder::ReleaseCredit(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.stage == 1) {
        lifetime.stage = 0;
        reinterpret_cast<containers::IntrusiveObjectList*>(&lifetime.owner->field_4c)->Clear();
    } else if (lifetime.stage == 0) {
        lifetime.stage = -1;
        reinterpret_cast<sim::SimActivity*>(lifetime.owner)->Destroy();
    }
    ReleaseRemaining(payload);
}
void PathFinder::ReleaseRemaining(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.stage >= 0) {
        // A ring cleanup that throws must still release the activity base.
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
    }
}
void PathFinder::ConstructActivity(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    PathFinder* const owner = lifetime.owner;
    sim::SimActivity::Initialize(owner, 0);
    owner->RestoreInterfaces();
    lifetime.stage = 0;
    auto& storage = *static_cast<volatile PathFinder*>(owner);
    void* const head = &owner->field_4c;
    storage.field_4c = head;
    storage.field_50 = head;
    const unsigned key = OpenSearchPools(lifetime.stage);
    void* const task = reinterpret_cast<sim::SimObject*>(owner)->AddTask(&key, 1.0f, 0, 1);
    PublishTask(owner, task);
    // Success transfers both credits to the completed object, without release.
    lifetime.stage = -1;
}
PathFinder* PathFinder::Initialize() {
    Lifetime lifetime{this, -1};
    platform::RunWithRuntimeCleanup(ConstructActivity, ReleaseRemaining, &lifetime);
    return this;
}
void PathFinder::DestroyActivity(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    PathFinder* const owner = lifetime.owner;
    owner->RestoreInterfaces();
    lifetime.stage = 1;
    reinterpret_cast<containers::IntrusiveObjectList*>(&owner->field_4c)->Clear();
    void* const task = CloseSearchPools(owner);
    reinterpret_cast<sim::SimObject*>(owner)->RemoveTask(task);
    kPublishedPathFinder.VolatileRef() = nullptr;
    ReleaseRemaining(payload);
}
void PathFinder::Destroy() {
    Lifetime lifetime{this, -1};
    platform::RunWithRuntimeCleanup(DestroyActivity, ReleaseRemaining, &lifetime);
}
void PathFinder::ReleaseFactoryAllocation(void* payload) {
    auto& lifetime = *static_cast<FactoryLifetime*>(payload);
    if (lifetime.allocationArmed) {
        lifetime.allocationArmed = false;
        // 881B50 passes raw block and size54 to this exact cdecl boundary.
        ::nfs::memory::FastMem::ReleaseBlock(lifetime.allocation, 0x54u);
    }
}
void PathFinder::CreateSingleton(void* payload) {
    auto& lifetime = *static_cast<FactoryLifetime*>(payload);
    PathFinder* finder = kPublishedPathFinder.VolatileRef();
    if (finder == nullptr) {
        void* const block = memory::FastMemAlloc(
            reinterpret_cast<memory::FastMem*>(NFS_AT(fastMemoryPool)), 0x54u, nullptr);
        lifetime.allocation = block;
        lifetime.allocationArmed = true;
        finder = block != nullptr ? static_cast<PathFinder*>(block)->Initialize() : nullptr;
        kPublishedPathFinder.VolatileRef() = finder;
    }
    // The held constructor answer is returned even if callbacks changed global.
    lifetime.result = finder;
    lifetime.allocationArmed = false;
}
void* PathFinder::FactoryInterface() {
    FactoryLifetime lifetime{nullptr, nullptr, false};
    platform::RunWithRuntimeCleanup(CreateSingleton, ReleaseFactoryAllocation, &lifetime);
    return lifetime.result != nullptr
        ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(lifetime.result) + 0x2c)
        : nullptr;
}

void* NFS_THISCALL PathFinder_PathFinder(void* self) {
    return static_cast<PathFinder*>(self)->Initialize();
}
void NFS_THISCALL Destroy_773e00(void* self) {
    static_cast<PathFinder*>(self)->Destroy();
}
void* PathFinderInstance_773ec0() { return PathFinder::FactoryInterface(); }

}  // namespace nfs::world

NFS_BIND_CODE(0x00773d00, nfs::world::PathFinder_PathFinder);
NFS_DIAGNOSTIC_CODE(0x00773d00, nfs::world::PathFinder_PathFinder);
NFS_BIND_CODE(0x00773e00, nfs::world::Destroy_773e00);
NFS_DIAGNOSTIC_CODE(0x00773e00, nfs::world::Destroy_773e00);
NFS_BIND_CODE(0x00773ec0, nfs::world::PathFinderInstance_773ec0);
NFS_DIAGNOSTIC_CODE(0x00773ec0, nfs::world::PathFinderInstance_773ec0);

namespace nfs::world { void NFS_THISCALL Destroy_773e00(void*); }

namespace nfs::world {
// 0x0077B6F0: native4; flags remain by value across destruction.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL PathFinder::Delete(void* storage, unsigned flags) {
    ::nfs::world::Destroy_773e00(storage);
    if ((flags & 1) != 0 && storage != nullptr) {
        memory::FastMemFree(memory::kFastMem, storage, 0x54, nullptr);
    }
    return storage;
}

template <unsigned Offset, auto Delete>
void* NFS_THISCALL DeleteFromInterface(void* face, unsigned flags) {
    return Delete(static_cast<char*>(face) - Offset, flags);
}

} // namespace nfs::world

NFS_BIND_CODE(0x0077b6f0, nfs::world::PathFinder::Delete);
NFS_DIAGNOSTIC_CODE(0x0077b6f0, nfs::world::PathFinder::Delete);

NFS_BIND_CODE(0x00773dd0, nfs::world::DeleteFromInterface<0x08u, &nfs::world::PathFinder::Delete>);
NFS_DIAGNOSTIC_CODE(0x00773dd0, nfs::world::DeleteFromInterface<0x08u, &nfs::world::PathFinder::Delete>);
NFS_BIND_CODE(0x00773de0, nfs::world::DeleteFromInterface<0x2cu, &nfs::world::PathFinder::Delete>);
NFS_DIAGNOSTIC_CODE(0x00773de0, nfs::world::DeleteFromInterface<0x2cu, &nfs::world::PathFinder::Delete>);
NFS_BIND_CODE(0x00773df0, nfs::world::DeleteFromInterface<0x38u, &nfs::world::PathFinder::Delete>);
NFS_DIAGNOSTIC_CODE(0x00773df0, nfs::world::DeleteFromInterface<0x38u, &nfs::world::PathFinder::Delete>);
