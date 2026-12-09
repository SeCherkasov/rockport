#include "game/sim/interface_registry.h"
#include "game/input/feedback/vehicle_force_feedback.h"
#include "game/memory/runtime_memory.h"

#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
namespace {

struct ListCleanup {
    VehicleForceFeedback* feedback;
    void* registrationList;
    int channel;
    volatile bool armed;
};

sim::InterfaceRegistry* MemberList(VehicleForceFeedback* feedback) {
    return reinterpret_cast<sim::InterfaceRegistry*>(
        reinterpret_cast<unsigned>(feedback) + offsetof(VehicleForceFeedback, listStorage));
}

void ReleaseConstructionCredit(void* payload) {
    auto& cleanup = *static_cast<ListCleanup*>(payload);
    if (cleanup.armed) {
        cleanup.armed = false;
        MemberList(cleanup.feedback)->Release();
    }
}

void ReleaseDestructionCredit(void* payload) {
    auto& cleanup = *static_cast<ListCleanup*>(payload);
    if (cleanup.armed) {
        cleanup.armed = false;
        const unsigned self = Opaque(reinterpret_cast<unsigned>(cleanup.feedback));
        void* const list = self != 0u ? reinterpret_cast<void*>(self + 8u) : nullptr;
        static_cast<sim::InterfaceRegistry*>(list)->Release();
    }
}

void InitializeFeedback(void* payload) {
    auto& cleanup = *static_cast<ListCleanup*>(payload);
    VehicleForceFeedback* const feedback = cleanup.feedback;
    auto* const fields = static_cast<volatile VehicleForceFeedback*>(feedback);
    void* const storage = MemberList(feedback);
    sim::InterfaceRegistry::Initialize(storage, 0u);
    const unsigned self = Opaque(reinterpret_cast<unsigned>(feedback));
    void* const list = self != 0u ? storage : nullptr;
    cleanup.armed = true;
    fields->vtable = NFS_AT(sharedUnitAndBaseInterface, 4);
    fields->registrationList = list;
    static_cast<sim::InterfaceRegistry*>(list)->Insert(CodeAddress(0x00627880u), feedback);
    fields->channel = cleanup.channel;
    fields->vtable = NFS_AT(rdata_008A7A1C, 0x14);
    fields->unk_1c = 0;
    fields->unk_1d = 1;
    cleanup.armed = false;
}

void DestroyFeedback(void* payload) {
    auto& cleanup = *static_cast<ListCleanup*>(payload);
    auto* const fields = static_cast<volatile VehicleForceFeedback*>(cleanup.feedback);
    cleanup.armed = true;
    fields->vtable = NFS_AT(sharedUnitAndBaseInterface, 4);
    static_cast<sim::InterfaceRegistry*>(cleanup.registrationList)->Remove(cleanup.feedback);
    cleanup.armed = false;
    MemberList(cleanup.feedback)->Release();
}

}  // namespace

void VehicleForceFeedback::Initialize(int channelIndex) {
    ListCleanup cleanup{this, nullptr, channelIndex, false};
    platform::RunWithRuntimeCleanup(
        InitializeFeedback, ReleaseConstructionCredit, &cleanup);
}

void VehicleForceFeedback::Destroy() {
    void* const list = static_cast<volatile VehicleForceFeedback*>(this)->registrationList;
    ListCleanup cleanup{this, list, 0, false};
    platform::RunWithRuntimeCleanup(
        DestroyFeedback, ReleaseDestructionCredit, &cleanup);
}

void* VehicleForceFeedback::Delete(const unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}

namespace {

__attribute__((force_align_arg_pointer, noipa))
void* DeleteVehicleFeedbackStorage(VehicleForceFeedback* object, unsigned* argument) {
    return object->Delete(*argument);
}

}  // namespace

void* NFS_THISCALL VehicleForceFeedback::DeleteEntry(VehicleForceFeedback*, unsigned) {
    // Keep the caller's stack word live across the callbacks in the owner.
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&DeleteVehicleFeedbackStorage) : "memory");
}

}  // namespace nfs::input
