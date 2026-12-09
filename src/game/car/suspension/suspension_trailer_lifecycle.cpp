#include "game/car/lifecycle/interface_deletion.h"
#include "game/car/suspension/suspensiontrailer.h"
#include "game/car/suspension/suspension_base.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {
unsigned NFS_THISCALL StoreTrailerSettingBits(SuspensionTrailer* self, unsigned bits) {
    static_assert(offsetof(SuspensionTrailer, unk_6c) == 0x6c);
    self->unk_6c = bits;
    return bits;
}

long double NFS_THISCALL LoadTrailerSetting(const SuspensionTrailer* self) {
    long double value;
    asm volatile("flds %1" : "=t"(value) : "m"(self->unk_6c));
    return value;
}

using TrailerOwnerSlot = unsigned NFS_THISCALL(TrailerOwnerInterface*);

struct __attribute__((may_alias)) TrailerOwnerTable {
    unsigned char unk_00[0xb0];
    TrailerOwnerSlot* slot_b0;
};
static_assert(offsetof(TrailerOwnerTable, slot_b0) == 0xb0);

struct __attribute__((may_alias)) TrailerOwnerInterface {
    const TrailerOwnerTable* table;
};

namespace {
struct __attribute__((may_alias)) TrailerWheelAllocation {
    unsigned char unk_00[0x9c];
    attrib::CollectionHandle attributes;
    unsigned char unk_b0[0x5c];
};
static_assert(offsetof(TrailerWheelAllocation, attributes) == 0x9c);
static_assert(sizeof(TrailerWheelAllocation) == 0x10c);

struct TrailerSuspensionDestruction {
    SuspensionTrailer& suspension;
    volatile int credit = -1;

    void ReleaseWheels() {
        // Native fixes the count at four and holds each allocation across
        // collection release. There is no additional per-wheel unwind credit.
        for (unsigned index = 0; index < 4; ++index) {
            auto* const wheel = static_cast<TrailerWheelAllocation*>(suspension.wheels[index]);
            if (wheel != nullptr) {
                wheel->attributes.Release();
                memory::FastMemFree(memory::kFastMem, wheel, sizeof(*wheel), nullptr);
            }
        }
    }

    static void DestroyMembers(void* payload) {
        auto& state = *static_cast<TrailerSuspensionDestruction*>(payload);
        state.suspension.primaryTable = NFS_AT(rdata_008ABCE0, 0x80);
        state.suspension.secondaryTable = NFS_AT(rdata_008ABCE0, 0x78);
        state.suspension.suspensionTable = NFS_AT(rdata_008ABCE0);
        state.credit = 3;
        state.ReleaseWheels();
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
        auto& state = *static_cast<TrailerSuspensionDestruction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        switch (credit) {
        case 3: state.suspension.unk_b8Collection.Release(); break;
        case 2: state.suspension.unk_a4Collection.Release(); break;
        case 1: state.suspension.unk_90Collection.Release(); break;
        case 0: SuspensionBase::DestroyEntry(&state.suspension); break;
        default: break;
        }
    }

    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<TrailerSuspensionDestruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};
}  // namespace

unsigned NFS_THISCALL SuspensionTrailer::ForwardToOwner(
    const volatile unsigned* interfaceTable, unsigned /*unused*/) {
    // This table receives the interface at +0x4c. BehaviorComponent puts
    // the vehicle interface in the preceding word (0x006774D8).
    const auto* const suspension = reinterpret_cast<const volatile SuspensionTrailer*>(
        reinterpret_cast<const volatile unsigned char*>(interfaceTable)
        - offsetof(SuspensionTrailer, suspensionTable));
    TrailerOwnerInterface* const owner = suspension->ownerInterface;
    return owner->table->slot_b0(owner);
}

void SuspensionTrailer::Destroy() {
    TrailerSuspensionDestruction destruction{*this};
    platform::RunWithRuntimeCleanup(&TrailerSuspensionDestruction::DestroyMembers,
                                   &TrailerSuspensionDestruction::ReleaseRemaining,
                                   &destruction);
}

void NFS_THISCALL SuspensionTrailer::DestroyEntry(void* self) {
    static_cast<SuspensionTrailer*>(self)->Destroy();
}

void* SuspensionTrailer::DeleteIncoming(SuspensionTrailer* suspension,
                                        const volatile unsigned char* originalFlags) {
    DestroyEntry(suspension);
    // Native6B2F08 reads the original incoming byte after destruction.
    const unsigned char flags = *originalFlags;
    if ((flags & 1u) != 0 && suspension != nullptr) {
        memory::FastMemFree(memory::kFastMem, suspension, sizeof(*suspension), nullptr);
    }
    return suspension;
}

__attribute__((naked, noipa)) void* NFS_THISCALL SuspensionTrailer::DeleteEntry(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SuspensionTrailer::DeleteIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006ae0d0, nfs::car::StoreTrailerSettingBits);
NFS_DIAGNOSTIC_CODE(0x006ae0d0, nfs::car::StoreTrailerSettingBits);
NFS_BIND_CODE(0x006ae0e0, nfs::car::LoadTrailerSetting);
NFS_DIAGNOSTIC_CODE(0x006ae0e0, nfs::car::LoadTrailerSetting);
NFS_BIND_CODE(0x006ad1a0, nfs::car::SuspensionTrailer::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006ad1a0, nfs::car::SuspensionTrailer::DestroyEntry);
NFS_BIND_CODE(0x006ad4c0, nfs::car::SuspensionTrailer::ForwardToOwner);
NFS_DIAGNOSTIC_CODE(0x006ad4c0, nfs::car::SuspensionTrailer::ForwardToOwner);
NFS_BIND_CODE(0x006b2f00, nfs::car::SuspensionTrailer::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b2f00, nfs::car::SuspensionTrailer::DeleteEntry);

NFS_BIND_CODE(0x006ad4d0, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionTrailer, 0x08u>);
NFS_DIAGNOSTIC_CODE(0x006ad4d0, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionTrailer, 0x08u>);
NFS_BIND_CODE(0x006ad4e0, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionTrailer, 0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006ad4e0, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionTrailer, 0x4cu>);
