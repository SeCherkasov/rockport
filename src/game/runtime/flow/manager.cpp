#include "game/runtime/flow/manager.h"
#include "game/runtime/flow/flow_memory_snapshot.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/images/frontend_attributes.h"
#include "game/frontend/manager/resources.h"
#include "game/memory/allocation/heap.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::game {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

const char* UnloadFrontendStepName() {
    alignas(4) static constexpr char name[0x14] = "UnloadingFrontEnd";
    return name;
}
}  // namespace

GameFlowManager& GameFlowManager::Current() {
    return *reinterpret_cast<GameFlowManager*>(NFS_AT(publishedGameFlow));
}

void GameFlowManager::Service() {
    StepCallback callback = pendingStep;
    if (callback != nullptr) {
        for (;;) {
            void* const argument = stepArgument;
            ::nfs::StoreWord<void*>(this, 0, nullptr);
            stepArgument = nullptr;
            stepName = nullptr;
            // 664b80 has no native arguments. Keep its published identity,
            // but enter the C++ owner with its actual contract.
            if (callback == CodeAddress<StepCallback>(0x00664b80u)) {
                frontend::FrontendResources::BeginTransition();
            } else if (callback == CodeAddress<StepCallback>(0x00667010u)) {
                frontend::FrontendResources::BeginUnloading();
            } else {
                callback(argument);
            }
            StepCallback const next = pendingStep;
            if (next == callback || next == nullptr) break;
            callback = next;
        }
    }
    TailCallback const tail = tailCallback;
    if (tail != nullptr) tail();
}

void GameFlowManager::ScheduleTransition(StepCallback callback, const char* name) {
    if (pendingStep != nullptr) pendingStep = nullptr;
    if (asynchronous != 0) asynchronous = 0;
    ::nfs::StoreWord<StepCallback>(this, 0, callback);
    stepName = name;
    stepArgument = nullptr;
}

void GameFlowManager::BeginAsynchronousStage(const char* name) {
    if (pendingStep != nullptr) pendingStep = nullptr;
    asynchronous = 1;
    asynchronousName = name;
    asynchronousArgument = 0;
}

void GameFlowManager::LoadFrontend() {
    auto& snapshot = FlowMemorySnapshot::Current();
    snapshot.freeBytes = memory::HeapTotalFree(0);
    snapshot.allocationNumber = memory::HeapAllocationCount();
    snapshot.largestBlock = memory::HeapLargestFreeBlock(0);

    attrib::FrontendAttributes::Load(false);

    // Preserve the identity used by the legacy transition tables. Service
    // recognizes this step and invokes the no-argument C++ operation.
    ScheduleTransition(CodeAddress<StepCallback>(0x00664b80u),
                       ::nfs::OpaqueAt<const char>(NFS_AT(rdata_008A8FE4)));
}

unsigned GameFlowManager::State() const { return state; }

void GameFlowManager::UnloadFrontend() {
    ScheduleTransition(CodeAddress<StepCallback>(0x00667010u),
                       UnloadFrontendStepName());
}

void GameFlowManager::RequestRegion() {
    ScheduleTransition(CodeAddress<StepCallback>(0x00666f90u),
                       reinterpret_cast<const char*>(NFS_AT(rdata_008A922C)));
}

bool GameFlowManager::IsKindFourOrFive() const {
    const unsigned current = state;
    return current == 4u || current == 5u;
}

}  // namespace nfs::game

namespace nfs::sweep23 {
void NFS_THISCALL GameFlowManager_Service(void* self) {
    static_cast<game::GameFlowManager*>(self)->Service();
}
void NFS_THISCALL GameFlowManager_UnloadFrontend(void* self) {
    static_cast<game::GameFlowManager*>(self)->UnloadFrontend();
}
void NFS_THISCALL GameFlowManager_RequestRegion(void* self) {
    static_cast<game::GameFlowManager*>(self)->RequestRegion();
}
}  // namespace nfs::sweep23

namespace nfs::attrib {
void NFS_THISCALL GameFlowManager_LoadFrontend(game::GameFlowManager* self) {
    self->LoadFrontend();
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x006596a0, nfs::sweep23::GameFlowManager_Service);
NFS_DIAGNOSTIC_CODE(0x006596a0, nfs::sweep23::GameFlowManager_Service);
NFS_BIND_CODE(0x006645c0, nfs::attrib::GameFlowManager_LoadFrontend);
NFS_DIAGNOSTIC_CODE(0x006645c0, nfs::attrib::GameFlowManager_LoadFrontend);
NFS_BIND_CODE(0x006596e0, nfs::sweep23::GameFlowManager_UnloadFrontend);
NFS_DIAGNOSTIC_CODE(0x006596e0, nfs::sweep23::GameFlowManager_UnloadFrontend);
NFS_BIND_CODE(0x00666fe0, nfs::sweep23::GameFlowManager_RequestRegion);
NFS_DIAGNOSTIC_CODE(0x00666fe0, nfs::sweep23::GameFlowManager_RequestRegion);
