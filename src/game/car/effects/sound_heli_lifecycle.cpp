#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/car/lifecycle/interface_deletion.h"
#include "game/attrib/behavior_component.h"
#include "game/car/effects/soundheli.h"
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
struct __attribute__((may_alias)) SoundHeliDestructionResources {
    volatile unsigned primaryTable;
    unsigned char unk_04[4];
    volatile unsigned secondaryTable;
    unsigned char unk_0c[0x40];
    sim::RegisteredInterface listener;
    void* volatile service;
    unsigned char unk_58[8];
};
static_assert(offsetof(SoundHeliDestructionResources, listener) == 0x4c);
static_assert(offsetof(SoundHeliDestructionResources, service) == 0x54);
static_assert(sizeof(SoundHeliDestructionResources) == sizeof(SoundHeli));

struct SoundHeliDestruction {
    SoundHeli* const helicopter;
    volatile int credit = -1;

    SoundHeliDestructionResources& Resources() const {
        return *reinterpret_cast<SoundHeliDestructionResources*>(helicopter);
    }
    static void DestroyMembers(void* payload) {
        auto& state = *static_cast<SoundHeliDestruction*>(payload);
        auto& resources = state.Resources();
        resources.primaryTable = NFS_AT(rdata_008ABA10, 0x54);
        resources.secondaryTable = NFS_AT(rdata_008ABA10, 0x4c);
        resources.listener.table = NFS_AT(rdata_008ABA10, 0x44);
        void* service = resources.service;
        // Materialize native6A4B46's held read before arming its two credits.
        asm volatile("" : "+r"(service) :: "memory");
        state.credit = 1;
        if (service != nullptr) {
            reinterpret_cast<sim::SimObject*>(state.helicopter)->CloseService(service);
        }
        resources.listener.table = NFS_AT(sharedUnitAndBaseInterface, 0x4);
        void* const registry = resources.listener.registry;
        state.credit = 0;
        stl::SortedRemoveValue8(registry, &resources.listener);
        state.credit = -1;
        resources.primaryTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorPrimaryTableOffset);
        resources.secondaryTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorSecondaryTableOffset);
        reinterpret_cast<sim::SimObject*>(state.helicopter)->Destroy();
    }
    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<SoundHeliDestruction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        switch (credit) {
        case 1:
            sim::RegisteredInterface::ReleaseStorage(state.helicopter != nullptr
                ? &state.Resources().listener : nullptr);
            break;
        case 0: ::nfs::attrib::Behavior::ReleaseBaseEntry(state.helicopter); break;
        default: break;
        }
    }
    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<SoundHeliDestruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};
}  // namespace

unsigned NFS_THISCALL SoundHeli::MatchesServiceEntry(
        const volatile SoundHeli* helicopter, unsigned service, unsigned) {
    const bool matches = service == reinterpret_cast<unsigned>(helicopter->field_54) &&
                         helicopter->field_2d == 0;
    // Native replaces only AL; the other three bytes come from the query word.
    return (service & 0xffffff00u) | static_cast<unsigned>(matches);
}

void SoundHeli::Destroy() {
    SoundHeliDestruction destruction{this};
    platform::RunWithRuntimeCleanup(&SoundHeliDestruction::DestroyMembers,
                                   &SoundHeliDestruction::ReleaseRemaining, &destruction);
}
void NFS_THISCALL SoundHeli::DestroyEntry(void* self) {
    static_cast<SoundHeli*>(self)->Destroy();
}
void* SoundHeli::DeleteIncoming(SoundHeli* helicopter,
                               const volatile unsigned char* originalFlags) {
    DestroyEntry(helicopter);
    // Native6B0A28 reads the actual first-formal byte after destruction.
    const unsigned char flags = *originalFlags;
    if ((flags & 1u) != 0 && helicopter != nullptr) {
        memory::FastMemFree(memory::kFastMem, helicopter, sizeof(*helicopter), nullptr);
    }
    return helicopter;
}
__attribute__((naked, noipa)) void* NFS_THISCALL SoundHeli::DeleteEntry(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SoundHeli::DeleteIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a4b10, nfs::car::SoundHeli::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006a4b10, nfs::car::SoundHeli::DestroyEntry);
NFS_BIND_CODE(0x006b0a20, nfs::car::SoundHeli::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b0a20, nfs::car::SoundHeli::DeleteEntry);
NFS_BIND_CODE(0x00694980, nfs::car::SoundHeli::MatchesServiceEntry);
NFS_DIAGNOSTIC_CODE(0x00694980, nfs::car::SoundHeli::MatchesServiceEntry);

NFS_BIND_CODE(0x006a4af0, nfs::car::DeleteFromBorrowedInterface<nfs::car::SoundHeli, 0x08u>);
NFS_DIAGNOSTIC_CODE(0x006a4af0, nfs::car::DeleteFromBorrowedInterface<nfs::car::SoundHeli, 0x08u>);
NFS_BIND_CODE(0x006a4b00, nfs::car::DeleteFromBorrowedInterface<nfs::car::SoundHeli, 0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006a4b00, nfs::car::DeleteFromBorrowedInterface<nfs::car::SoundHeli, 0x4cu>);
