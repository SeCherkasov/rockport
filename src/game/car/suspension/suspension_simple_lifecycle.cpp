#include "game/car/lifecycle/interface_deletion.h"
#include "game/car/suspension/suspensionsimple.h"
#include "game/car/suspension/suspension_base.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {
void RemoveListener_6f8180(unsigned);

namespace {
struct __attribute__((may_alias)) SimpleWheelAllocation {
    unsigned char unk_00[0x9c];
    attrib::CollectionHandle attributes;
    unsigned char unk_b0[0x70];
};
static_assert(offsetof(SimpleWheelAllocation, attributes) == 0x9c);
static_assert(sizeof(SimpleWheelAllocation) == 0x120);

struct SimpleSuspensionDestruction {
    SuspensionSimple& suspension;
    volatile int credit = -1;

    static void ReleaseWheels(void* volatile* slots) {
        // Native holds the slot-range address and each allocation; the four
        // slot values remain fresh across collection release and free.
        for (unsigned index = 0; index < 4; ++index) {
            auto* const wheel = static_cast<SimpleWheelAllocation*>(slots[index]);
            if (wheel != nullptr) {
                wheel->attributes.Release();
                memory::FastMemFree(memory::kFastMem, wheel, sizeof(*wheel), nullptr);
            }
        }
    }

    static void DestroyMembers(void* payload) {
        auto& state = *static_cast<SimpleSuspensionDestruction*>(payload);
        SuspensionSimple& suspension = state.suspension;
        unsigned* const listener =
            const_cast<unsigned*>(&suspension.collisionListenerTable);
        suspension.primaryTable = NFS_AT(rdata_008ABB80, 0x130);
        suspension.secondaryTable = NFS_AT(rdata_008ABB80, 0x128);
        suspension.suspensionTable = NFS_AT(rdata_008ABB80, 0xb0);
        suspension.collisionListenerTable = NFS_AT(rdata_008ABB80, 0xac);
        suspension.listenerTypeTable = NFS_AT(rdata_008ABB80, 0xa8);
        state.credit = 4;
        ReleaseWheels(suspension.wheels);
        // There is no separate listener cleanup credit. Native removes it
        // after the four wheels while all four collection credits are armed.
        RemoveListener_6f8180(reinterpret_cast<unsigned>(listener));
        state.credit = 3;
        suspension.unk_d4Collection.Release();
        state.credit = 2;
        suspension.unk_c0Collection.Release();
        state.credit = 1;
        suspension.unk_acCollection.Release();
        state.credit = 0;
        suspension.unk_98Collection.Release();
        state.credit = -1;
        SuspensionBase::DestroyEntry(&suspension);
    }

    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<SimpleSuspensionDestruction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        switch (credit) {
        case 4: state.suspension.unk_d4Collection.Release(); break;
        case 3: state.suspension.unk_c0Collection.Release(); break;
        case 2: state.suspension.unk_acCollection.Release(); break;
        case 1: state.suspension.unk_98Collection.Release(); break;
        case 0: SuspensionBase::DestroyEntry(&state.suspension); break;
        default: break;
        }
    }

    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<SimpleSuspensionDestruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};
}  // namespace

void SuspensionSimple::Destroy() {
    SimpleSuspensionDestruction destruction{*this};
    platform::RunWithRuntimeCleanup(&SimpleSuspensionDestruction::DestroyMembers,
                                   &SimpleSuspensionDestruction::ReleaseRemaining,
                                   &destruction);
}

void NFS_THISCALL SuspensionSimple::DestroyEntry(void* self) {
    static_cast<SuspensionSimple*>(self)->Destroy();
}

void* SuspensionSimple::DeleteIncoming(SuspensionSimple* suspension,
                                       const volatile unsigned char* originalFlags) {
    DestroyEntry(suspension);
    // Native6B2848 reads the original incoming byte after destruction.
    const unsigned char flags = *originalFlags;
    if ((flags & 1u) != 0 && suspension != nullptr) {
        memory::FastMemFree(memory::kFastMem, suspension, sizeof(*suspension), nullptr);
    }
    return suspension;
}

__attribute__((naked, noipa)) void* NFS_THISCALL SuspensionSimple::DeleteEntry(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SuspensionSimple::DeleteIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006ac0a0, nfs::car::SuspensionSimple::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006ac0a0, nfs::car::SuspensionSimple::DestroyEntry);
NFS_BIND_CODE(0x006b2840, nfs::car::SuspensionSimple::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b2840, nfs::car::SuspensionSimple::DeleteEntry);

NFS_BIND_CODE(0x006ac440, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionSimple, 0x08u>);
NFS_DIAGNOSTIC_CODE(0x006ac440, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionSimple, 0x08u>);
NFS_BIND_CODE(0x006ac450, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionSimple, 0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006ac450, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionSimple, 0x4cu>);
