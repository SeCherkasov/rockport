#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/car/lifecycle/interface_deletion.h"
#include "game/attrib/behavior_component.h"
#include "game/car/effects/soundcar.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/object.h"
#include "game/sim/registered_interface.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
// A borrowed view adds no implicit destruction to the simulation object.
struct __attribute__((may_alias)) SoundCarDestructionResources {
    volatile unsigned primaryTable;
    unsigned char unk_04[4];
    volatile unsigned secondaryTable;
    unsigned char unk_0c[0x40];
    sim::RegisteredInterface primaryListener;
    sim::RegisteredInterface secondaryListener;
    void* volatile service;
    unsigned char unk_60[0x24];
    attrib::CollectionHandle specifications;
};
static_assert(offsetof(SoundCarDestructionResources, primaryListener) == 0x4c);
static_assert(offsetof(SoundCarDestructionResources, secondaryListener) == 0x54);
static_assert(offsetof(SoundCarDestructionResources, service) == 0x5c);
static_assert(offsetof(SoundCarDestructionResources, specifications) == 0x84);
static_assert(sizeof(SoundCarDestructionResources) == sizeof(SoundCar));

struct SoundCarDestruction {
    SoundCar* const car;
    volatile int credit = -1;

    SoundCarDestructionResources& Resources() const {
        return *reinterpret_cast<SoundCarDestructionResources*>(car);
    }
    static void DestroyMembers(void* payload) {
        auto& state = *static_cast<SoundCarDestruction*>(payload);
        auto& resources = state.Resources();
        resources.primaryTable = NFS_AT(rdata_008AB8F8, 0xdc);
        resources.secondaryTable = NFS_AT(rdata_008AB8F8, 0xd4);
        resources.primaryListener.table = NFS_AT(rdata_008AB8F8, 0xcc);
        resources.secondaryListener.table = NFS_AT(rdata_008AB8F8, 0xc4);
        void* service = resources.service;
        // Native6A3E60 holds this read before arming the remaining credits.
        asm volatile("" : "+r"(service) :: "memory");
        state.credit = 3;
        if (service != nullptr) {
            reinterpret_cast<sim::SimObject*>(state.car)->CloseService(service);
        }
        state.credit = 2;
        resources.specifications.Release();
        resources.secondaryListener.table = NFS_AT(sharedUnitAndBaseInterface, 0x4);
        void* const secondaryRegistry = resources.secondaryListener.registry;
        state.credit = 1;
        stl::SortedRemoveValue8(secondaryRegistry, &resources.secondaryListener);
        resources.primaryListener.table = NFS_AT(sharedUnitAndBaseInterface, 0x4);
        void* const primaryRegistry = resources.primaryListener.registry;
        state.credit = 0;
        stl::SortedRemoveValue8(primaryRegistry, &resources.primaryListener);
        state.credit = -1;
        resources.primaryTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorPrimaryTableOffset);
        resources.secondaryTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorSecondaryTableOffset);
        reinterpret_cast<sim::SimObject*>(state.car)->Destroy();
    }
    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<SoundCarDestruction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        switch (credit) {
        case 3: state.Resources().specifications.Release(); break;
        case 2:
            sim::RegisteredInterface::ReleaseStorage(state.car != nullptr
                ? &state.Resources().secondaryListener : nullptr);
            break;
        case 1:
            sim::RegisteredInterface::ReleaseStorage(state.car != nullptr
                ? &state.Resources().primaryListener : nullptr);
            break;
        case 0: ::nfs::attrib::Behavior::ReleaseBaseEntry(state.car); break;
        default: break;
        }
    }
    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<SoundCarDestruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};
}  // namespace

void SoundCar::Destroy() {
    SoundCarDestruction destruction{this};
    platform::RunWithRuntimeCleanup(&SoundCarDestruction::DestroyMembers,
                                   &SoundCarDestruction::ReleaseRemaining, &destruction);
}
void NFS_THISCALL SoundCar::DestroyEntry(void* self) {
    static_cast<SoundCar*>(self)->Destroy();
}
void* SoundCar::DeleteIncoming(SoundCar* car, const volatile unsigned char* originalFlags) {
    DestroyEntry(car);
    // Native6B0608 reads the original first-formal byte after destruction.
    const unsigned char flags = *originalFlags;
    if ((flags & 1u) != 0 && car != nullptr) {
        memory::FastMemFree(memory::kFastMem, car, sizeof(*car), nullptr);
    }
    return car;
}
__attribute__((naked, noipa)) void* NFS_THISCALL SoundCar::DeleteEntry(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SoundCar::DeleteIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a3e20, nfs::car::SoundCar::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006a3e20, nfs::car::SoundCar::DestroyEntry);
NFS_BIND_CODE(0x006b0600, nfs::car::SoundCar::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b0600, nfs::car::SoundCar::DeleteEntry);

NFS_BIND_CODE(0x006a3f30, nfs::car::DeleteFromBorrowedInterface<nfs::car::SoundCar, 0x08u>);
NFS_DIAGNOSTIC_CODE(0x006a3f30, nfs::car::DeleteFromBorrowedInterface<nfs::car::SoundCar, 0x08u>);
NFS_BIND_CODE(0x006a3f40, nfs::car::DeleteFromBorrowedInterface<nfs::car::SoundCar, 0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006a3f40, nfs::car::DeleteFromBorrowedInterface<nfs::car::SoundCar, 0x4cu>);
NFS_BIND_CODE(0x006a3f50, nfs::car::DeleteFromBorrowedInterface<nfs::car::SoundCar, 0x54u>);
NFS_DIAGNOSTIC_CODE(0x006a3f50, nfs::car::DeleteFromBorrowedInterface<nfs::car::SoundCar, 0x54u>);
