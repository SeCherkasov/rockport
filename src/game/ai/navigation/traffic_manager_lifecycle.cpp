#include "game/memory/pools/fast_memory.h"
#include "game/ai/vehicles/dispatch_tables.h"
#include "game/ai/navigation/traffic_manager_internal.h"
#include "game/message/queues/actionqueue.h"
#include "game/memory/legacy/memory.h"
#include "game/attrib/database/attribute_entries.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"
#include "game/ai/original_data/manager_publication.h"
#include "core/original.h"

namespace nfs::stl { void NFS_THISCALL Drain_41ae00(void*); }
namespace nfs::sweep13 { void NFS_THISCALL Destructor_76e220(void*); }
namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
}
void AITrafficManager::PublishPopulationTables() {
    activity.object.table = dispatch::PursuitVehiclesAndTraffic::At<0x304u>();
    activity.object.taskInterface.table = dispatch::PursuitVehiclesAndTraffic::At<0x2fcu>();
    activity.activityInterface.link.table = dispatch::PursuitVehiclesAndTraffic::At<0x2e8u>();
    activity.listener.table = dispatch::PursuitVehiclesAndTraffic::At<0x2ccu>();
    populationListener.table = dispatch::PursuitVehiclesAndTraffic::At<0x2c4u>();
}
void AITrafficManager::ClearPopulationPatternCatalog() {
    TrafficPatternName* const first = patternCatalog.first;
    if (first != nullptr) {
        const unsigned bytes = reinterpret_cast<unsigned>(patternCatalog.end) -
                               reinterpret_cast<unsigned>(first);
        const unsigned capacityBytes = static_cast<unsigned>(static_cast<int>(bytes) >> 3) << 3;
        memory::FastMemFree(memory::kFastMem,first,capacityBytes,nullptr);
    }
    patternCatalog.first = nullptr;
    patternCatalog.last = nullptr;
    patternCatalog.end = nullptr;
}
void AITrafficManager::ReleasePopulationRing() {
    stl::Drain_41ae00(&ownedPopulationVehicles);
    void* const head = ownedPopulationVehicles.head;
    if (head != nullptr) memory::FastMemFree(memory::kFastMem,head,12,nullptr);
    ownedPopulationVehicles.head = nullptr;
}
void AITrafficManager::ReleaseLifetimeCredit(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const self = state.self;
    const int credit = state.credit;
    if (credit >= 8) {
        state.credit = 6;
        state.localPattern.Release();
    } else if (credit == 7) {
        state.credit = 6;
        // Constructor allocation credit 7 names sized delete 0x402AD0.
        ::nfs::memory::FastMem::ReleaseBlock(state.allocatedQueue,0x28c);
    } else if (credit == 6) {
        state.credit = 5;
        self->ownedPattern.Release();
    } else if (credit == 5) {
        state.credit = 4;
        sweep13::Destructor_76e220(self->unk_populationSpawnNavigation);
    } else if (credit == 4) {
        state.credit = 3;
        self->ClearPopulationPatternCatalog();
    } else if (credit == 3) {
        state.credit = 2;
        self->ReleasePopulationRing();
    } else if (credit == 2) {
        state.credit = 1;
        self->vehicleCache.Release();
    } else if (credit == 1) {
        state.credit = 0;
        if (state.constructing) {
            using ListenerDestructor = void NFS_THISCALL(void*);
            CodeAt<ListenerDestructor>(0x004103d0)(&self->populationListener);
        } else {
            Global<sim::RegisteredInterface* volatile>(NFS_AT(trafficManagerListener)) = nullptr;
            self->populationListener.Release();
        }
    } else if (credit == 0) {
        state.credit = -1;
        self->activity.Destroy();
    }
}
void AITrafficManager::ReleaseLifetime(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    while (state.credit >= 0)
        platform::RunWithRuntimeCleanup(ReleaseLifetimeCredit,ReleaseLifetime,payload);
}
void AITrafficManager::DestroyLifetime(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const self = state.self;
    self->PublishPopulationTables();
    self->vehicleCache.table = dispatch::PursuitVehiclesAndTraffic::At<0x2b4u>();
    state.credit = 6;
    self->activity.object.RemoveTask(self->populationTask);
    message::ActionQueue* const queue = self->populationQueue;
    if (queue != nullptr) {
        queue->Destroy();
        memory::FastMemFree(memory::kFastMem,queue,0x28c,nullptr);
        self->populationQueue = nullptr;
    }
    ReleaseLifetime(payload);
}
void NFS_THISCALL AITrafficManager::Destroy(AITrafficManager* self) {
    Lifetime state{self,false};
    platform::RunWithRuntimeCleanup(DestroyLifetime,ReleaseLifetime,&state);
}
void* AITrafficManager::DeleteArgument(AITrafficManager* self,
                                      const volatile unsigned* actualFlags) {
    Destroy(self);
    const unsigned char flags = *reinterpret_cast<const volatile unsigned char*>(actualFlags);
    void* const storage = Opaque(static_cast<void*>(self));
    if ((flags & 1u) != 0 && storage != nullptr)
        memory::FastMemFree(memory::kFastMem,storage,0x3b4,nullptr);
    return self;
}
void* __attribute__((naked,noipa)) NFS_THISCALL AITrafficManager::Delete(AITrafficManager*,unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 ::"i"(&DeleteArgument):"memory");
}
}
NFS_BIND_CODE(0x00432e90,nfs::ai::AITrafficManager::Destroy);
NFS_DIAGNOSTIC_CODE(0x00432e90,nfs::ai::AITrafficManager::Destroy);
NFS_BIND_CODE(0x00434fb0,nfs::ai::AITrafficManager::Delete);
NFS_DIAGNOSTIC_CODE(0x00434fb0,nfs::ai::AITrafficManager::Delete);

namespace nfs::ai {
const char* AITrafficManager::NativeTypeName() {
    return reinterpret_cast<const char*>(dispatch::kTrafficManagerFactoryName.Address());
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00433020, nfs::ai::AITrafficManager::NativeTypeName);
NFS_DIAGNOSTIC_CODE(0x00433020, nfs::ai::AITrafficManager::NativeTypeName);
