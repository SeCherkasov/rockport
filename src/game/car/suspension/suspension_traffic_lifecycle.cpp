#include "game/car/lifecycle/interface_deletion.h"
#include "game/car/suspension/suspensiontraffic.h"
#include "game/car/suspension/suspension_base.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {
namespace {
struct __attribute__((may_alias)) TrafficWheelAllocation {
    unsigned char unk_00[0x9c];
    attrib::CollectionHandle attributes;
    unsigned char unk_b0[0x5c];
};
static_assert(offsetof(TrafficWheelAllocation, attributes) == 0x9c);
static_assert(sizeof(TrafficWheelAllocation) == 0x10c);

struct TrafficSuspensionDestruction {
    SuspensionTraffic& suspension;
    volatile int credit = -1;

    void ReleaseWheels() {
        // Native fixes the count at four and holds each allocation across
        // collection release. There is no additional per-wheel unwind credit.
        for (unsigned index = 0; index < 4; ++index) {
            auto* const wheel = static_cast<TrafficWheelAllocation*>(suspension.wheels[index]);
            if (wheel != nullptr) {
                wheel->attributes.Release();
                memory::FastMemFree(memory::kFastMem, wheel, sizeof(*wheel), nullptr);
            }
        }
    }

    static void DestroyMembers(void* payload) {
        auto& state = *static_cast<TrafficSuspensionDestruction*>(payload);
        state.suspension.primaryTable = NFS_AT(rdata_008ABB80, 0x80);
        state.suspension.secondaryTable = NFS_AT(rdata_008ABB80, 0x78);
        state.suspension.suspensionTable = NFS_AT(rdata_008ABB80);
        state.credit = 4;
        state.ReleaseWheels();
        state.credit = 3;
        state.suspension.unk_ccCollection.Release();
        state.credit = 2;
        state.suspension.unk_b8Collection.Release();
        state.credit = 1;
        state.suspension.unk_a4Collection.Release();
        state.credit = 0;
        state.suspension.unk_90Collection.Release();
        state.credit = -1;
        SuspensionBase::DestroyEntry(&state.suspension);
    }

    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<TrafficSuspensionDestruction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        switch (credit) {
        case 4: state.suspension.unk_ccCollection.Release(); break;
        case 3: state.suspension.unk_b8Collection.Release(); break;
        case 2: state.suspension.unk_a4Collection.Release(); break;
        case 1: state.suspension.unk_90Collection.Release(); break;
        case 0: SuspensionBase::DestroyEntry(&state.suspension); break;
        default: break;
        }
    }

    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<TrafficSuspensionDestruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};
}  // namespace

void SuspensionTraffic::Destroy() {
    TrafficSuspensionDestruction destruction{*this};
    platform::RunWithRuntimeCleanup(&TrafficSuspensionDestruction::DestroyMembers,
                                   &TrafficSuspensionDestruction::ReleaseRemaining,
                                   &destruction);
}

void NFS_THISCALL SuspensionTraffic::DestroyEntry(void* self) {
    static_cast<SuspensionTraffic*>(self)->Destroy();
}

void* SuspensionTraffic::DeleteIncoming(SuspensionTraffic* suspension,
                                        const volatile unsigned char* originalFlags) {
    DestroyEntry(suspension);
    // Native6B23F8 reads the original incoming byte after destruction.
    const unsigned char flags = *originalFlags;
    if ((flags & 1u) != 0 && suspension != nullptr) {
        memory::FastMemFree(memory::kFastMem, suspension, sizeof(*suspension), nullptr);
    }
    return suspension;
}

__attribute__((naked, noipa)) void* NFS_THISCALL SuspensionTraffic::DeleteEntry(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SuspensionTraffic::DeleteIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006aaf50, nfs::car::SuspensionTraffic::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006aaf50, nfs::car::SuspensionTraffic::DestroyEntry);
NFS_BIND_CODE(0x006b23f0, nfs::car::SuspensionTraffic::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b23f0, nfs::car::SuspensionTraffic::DeleteEntry);

NFS_BIND_CODE(0x006ab290, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionTraffic, 0x08u>);
NFS_DIAGNOSTIC_CODE(0x006ab290, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionTraffic, 0x08u>);
NFS_BIND_CODE(0x006ab2a0, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionTraffic, 0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006ab2a0, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionTraffic, 0x4cu>);
