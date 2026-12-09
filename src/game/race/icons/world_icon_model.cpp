#include "game/world/original_data/world_object_slots.h"
#include "game/race/icons/world_icon.h"
#include "game/world/render/world_model.h"

#include "core/hook.h"
#include "game/memory/pools/slotpool.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
namespace {

struct ModelConstruction {
    const volatile unsigned* incomingName;
    void* volatile allocation = nullptr;
    world::WorldModel* result = nullptr;
    volatile bool armed = false;
};

void ConstructModel(void* payload) {
    auto& operation = *static_cast<ModelConstruction*>(payload);
    auto* const pool = *reinterpret_cast<memory::SlotPool* volatile*>(
        NFS_AT(worldModelPool));
    void* const allocation = pool->Allocate();
    operation.allocation = allocation;
    // 5de6b4/5de6b9 save the allocation and arm state 0 after Allocate,
    // including its null result. An allocation exception owns no credit.
    operation.armed = true;
    if (allocation != nullptr) {
        // 5de6c3 reads the original S4 only after allocation. The provider
        // receives separate outgoing homes, never the native caller's S4.
        const unsigned name = *operation.incomingName;
        const void* matrix = nullptr;
        const unsigned flags = 0;
        world::WorldModel* const model = world::WorldModel::InitializeFromName(
            allocation, name, matrix, flags);
        operation.result = model;
        if (model != nullptr) {
            auto* const bytes = reinterpret_cast<volatile unsigned char*>(model);
            bytes[0x28] = 0;
            bytes[0x2d] = 0;
        }
    }
    // The native success path discards the EH frame without releasing it.
    operation.armed = false;
}

void ReleaseFailedModel(void* payload) {
    auto& operation = *static_cast<ModelConstruction*>(payload);
    if (operation.armed) {
        operation.armed = false;
        void* const allocation = operation.allocation;
        // 874f10 -> 446570 reloads the published pool during unwinding.
        auto* const pool = *reinterpret_cast<memory::ObjPool* volatile*>(
            NFS_AT(worldModelPool));
        memory::ObjPool::ReleaseObjectTo(pool, allocation);
    }
}

}  // namespace

world::WorldModel* WorldIcon::CreateModel(unsigned name) {
    return CreateModelIncoming(&name);
}

world::WorldModel* WorldIcon::CreateModelIncoming(const volatile unsigned* name) {
    ModelConstruction operation{name};
    platform::RunWithRuntimeCleanup(ConstructModel, ReleaseFailedModel, &operation);
    return operation.result;
}

world::WorldModel* NFS_STDCALL WorldIcon::CreateModelEntry(unsigned) {
    // 5de690 ignores entry ECX and consumes one stack word, RET 4.
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        : : [body] "i"(&WorldIcon::CreateModelIncoming) : "memory");
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005de690, nfs::race::WorldIcon::CreateModelEntry);
NFS_DIAGNOSTIC_CODE(0x005de690, nfs::race::WorldIcon::CreateModelEntry);
