#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/engine/frontend_controller.h"
#include "game/frontend/engine/fengine.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void NFS_THISCALL MarkPackagesDirty_525a00(void*);

namespace {
using Free = void(void*);

template <class T>
volatile T& GlobalValue(unsigned address) {
    return *OpaqueAt<T>(address);
}

FEController* volatile& CurrentSlot() {
    return GlobalValue<FEController*>(NFS_AT(publishedFrontendController));
}

struct AllocationCredit {
    void* block = nullptr;
    unsigned tag;
    volatile bool armed = false;
};

void ReleaseFailedAllocation(void* payload) {
    auto& credit = *static_cast<AllocationCredit*>(payload);
    if (credit.armed) {
        credit.armed = false;
        ::nfs::memory::runtime::Release(credit.block);
    }
}

struct EngineCreation {
    AllocationCredit credit;
    FEController* controller;
};

void InitializeController(void* payload) {
    auto& creation = *static_cast<EngineCreation*>(payload);
    auto* const fields = static_cast<volatile FEController*>(creation.controller);
    fields->field_4 = 0;
    auto* engine = static_cast<FEngine*>(memory::runtime::Allocate(0x5250));
    creation.credit.block = engine;
    creation.credit.armed = true;
    if (engine != nullptr) {
        engine->Initialize();
    } else {
        engine = nullptr;
    }
    fields->engine = engine;
    void* const gameInterface = GlobalValue<void*>(NFS_AT(bss_0091CAD4));
    // Publication and this store remain inside the allocation credit.
    static_cast<volatile FEngine*>(Opaque(engine))->field_108 = gameInterface;
    FEngine* const firstInputEngine = fields->engine;
    creation.credit.armed = false;
    firstInputEngine->SetJoyPadCount(1);
    fields->engine->ResetInput();
    fields->engine->SetInputEnabled(1);
    static_cast<volatile FEngine*>(fields->engine)->field_1 = 1;
}

void ReleaseFailedEngine(void* payload) {
    auto& creation = *static_cast<EngineCreation*>(payload);
    ReleaseFailedAllocation(&creation.credit);
}

void CreateController(void* payload) {
    auto& credit = *static_cast<AllocationCredit*>(payload);
    void* const block = memory::runtime::Allocate(8);
    credit.block = block;
    credit.armed = true;
    auto* made = static_cast<FEController*>(block);
    if (made != nullptr) {
        made->Initialize();
    }
    CurrentSlot() = made;
    GlobalValue<unsigned>(NFS_AT(bss_0091CC24)) = 0;
    credit.armed = false;
}
}  // namespace

void FEController::Initialize() {
    EngineCreation creation{{nullptr, NFS_AT(rdata_0089B4B8)}, this};
    platform::RunWithRuntimeCleanup(
        InitializeController, ReleaseFailedEngine, &creation);
}

void FEController::Destroy() {
    FEngine* const held = static_cast<volatile FEController*>(this)->engine;
    if (held != nullptr) {
        FEngine::Destroy(held);
        CodeAt<Free>(0x00652b00u)(held);
    }
}

FEController* FEController::Delete(unsigned flags) {
    Destroy();
    if ((flags & 1u) != 0) {
        CodeAt<Free>(0x00652b00u)(this);
    }
    return this;
}

FEController* FEController::Current() {
    return CurrentSlot();
}

void FEController::NotifyPackagesChanged() {
    MarkPackagesDirty_525a00(this);
}

void FEController::EnsureCreated() {
    if (CurrentSlot() != nullptr) {
        return;
    }
    AllocationCredit credit{nullptr, NFS_AT(rdata_0089CC10)};
    platform::RunWithRuntimeCleanup(
        CreateController, ReleaseFailedAllocation, &credit);
}

void FEController::ReleaseCurrent() {
    FEController* const controller = CurrentSlot();
    if (controller == nullptr) {
        return;
    }
    controller->Destroy();
    CodeAt<Free>(0x00652b00u)(controller);
    CurrentSlot() = nullptr;
}
}  // namespace nfs::frontend
