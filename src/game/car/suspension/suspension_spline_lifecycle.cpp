#include "game/car/lifecycle/interface_deletion.h"
#include "game/car/suspension/suspension_base.h"
#include "game/car/suspension/suspensionspline.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/registered_interface.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {

namespace {
// Only the allocation's owned collection participates in this lifetime.
struct __attribute__((may_alias)) SplineWheelAllocation {
    unsigned char unk_00[0x9c];
    attrib::CollectionHandle attributes;
    unsigned char unk_b0[0x38];
};
static_assert(offsetof(SplineWheelAllocation, attributes) == 0x9c);
static_assert(sizeof(SplineWheelAllocation) == 0xe8);

// A lifetime view of the existing simulation layout; no second owner or
// implicit C++ destructors are introduced for its embedded resources.
struct __attribute__((may_alias)) SplineLifetimeView {
    volatile unsigned primaryTable;
    unsigned char unk_04[4];
    volatile unsigned secondaryTable;
    unsigned char unk_0c[0x40];
    volatile unsigned wheelInterfaceTable;
    unsigned char unk_50[0x40];
    sim::RegisteredInterface listener;
    attrib::CollectionHandle unk_98Collection;
    attrib::CollectionHandle unk_acCollection;
    attrib::CollectionHandle unk_c0Collection;
    unsigned char unk_d4[0xac];
    SplineWheelAllocation* volatile wheels[4];
};
static_assert(offsetof(SplineLifetimeView, secondaryTable) == 8);
static_assert(offsetof(SplineLifetimeView, wheelInterfaceTable) == 0x4c);
static_assert(offsetof(SplineLifetimeView, listener) == 0x90);
static_assert(offsetof(SplineLifetimeView, unk_98Collection) == 0x98);
static_assert(offsetof(SplineLifetimeView, unk_acCollection) == 0xac);
static_assert(offsetof(SplineLifetimeView, unk_c0Collection) == 0xc0);
static_assert(offsetof(SplineLifetimeView, wheels) == 0x180);
static_assert(sizeof(SplineLifetimeView) == sizeof(SuspensionSpline));

struct SplineDestruction {
    SuspensionSpline* const suspension;
    volatile int credit = -1;

    SplineLifetimeView& Resources() const {
        return *reinterpret_cast<SplineLifetimeView*>(suspension);
    }

    void ReleaseWheels() {
        for (unsigned index = 0; index < 4; ++index) {
            SplineWheelAllocation* const wheel = Resources().wheels[index];
            if (wheel != nullptr) {
                wheel->attributes.Release();
                memory::FastMemFree(memory::kFastMem, wheel,
                                    sizeof(SplineWheelAllocation), nullptr);
            }
        }
    }

    static void DestroyMembers(void* payload) {
        auto& state = *static_cast<SplineDestruction*>(payload);
        SplineLifetimeView& resources = state.Resources();
        resources.primaryTable = NFS_AT(rdata_008ABCE0, 0x160);
        resources.secondaryTable = NFS_AT(rdata_008ABCE0, 0x158);
        resources.wheelInterfaceTable = NFS_AT(rdata_008ABCE0, 0xe0);
        resources.listener.table = NFS_AT(rdata_008ABCE0, 0xa8);

        // The wheel loop has no per-wheel unwind credits in native6ADFE0.
        state.credit = 4;
        state.ReleaseWheels();
        state.credit = 3;
        resources.unk_c0Collection.Release();
        state.credit = 2;
        resources.unk_acCollection.Release();
        state.credit = 1;
        resources.unk_98Collection.Release();

        resources.listener.table = NFS_AT(sharedUnitAndBaseInterface, 0x4);
        void* const registry = resources.listener.registry;
        state.credit = 0;
        stl::SortedRemoveValue8(registry, &resources.listener);
        state.credit = -1;
        SuspensionBase::DestroyEntry(state.suspension);
    }

    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<SplineDestruction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        switch (credit) {
        case 4: state.Resources().unk_c0Collection.Release(); break;
        case 3: state.Resources().unk_acCollection.Release(); break;
        case 2: state.Resources().unk_98Collection.Release(); break;
        case 1: {
            // Native87D008 passes null for a null complete object.
            auto* const listener = state.suspension != nullptr
                ? &state.Resources().listener : nullptr;
            sim::RegisteredInterface::ReleaseStorage(listener);
            break;
        }
        case 0: SuspensionBase::DestroyEntry(state.suspension); break;
        default: break;
        }
    }

    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<SplineDestruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};
}  // namespace

void SuspensionSpline::Destroy() {
    SplineDestruction destruction{this};
    platform::RunWithRuntimeCleanup(&SplineDestruction::DestroyMembers,
                                   &SplineDestruction::ReleaseRemaining, &destruction);
}

void NFS_THISCALL SuspensionSpline::DestroyEntry(void* self) {
    static_cast<SuspensionSpline*>(self)->Destroy();
}

void* SuspensionSpline::DeleteIncoming(SuspensionSpline* suspension,
                                       const volatile unsigned char* originalFlags) {
    DestroyEntry(suspension);
    // Native6B3478 reads the original physical formal after destruction.
    const unsigned char flags = *originalFlags;
    if ((flags & 1u) != 0 && suspension != nullptr) {
        memory::FastMemFree(memory::kFastMem, suspension,
                            sizeof(SuspensionSpline), nullptr);
    }
    return suspension;
}

__attribute__((naked, noipa)) void* NFS_THISCALL SuspensionSpline::DeleteEntry(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SuspensionSpline::DeleteIncoming) : "memory");
}
// The construction listener is at +0x90. The other spline tables take different receivers.
template <std::size_t FieldOffset>
__attribute__((naked, noipa))
float NFS_THISCALL ReadSplineSuspensionListenerFloat(const sim::RegisteredInterface*) {
    constexpr auto offset = FieldOffset - offsetof(SplineLifetimeView, listener);
    asm volatile("flds %c0(%%ecx)\n\tret" : : "i"(offset));
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006adfe0, nfs::car::SuspensionSpline::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006adfe0, nfs::car::SuspensionSpline::DestroyEntry);
NFS_BIND_CODE(0x006b3470, nfs::car::SuspensionSpline::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b3470, nfs::car::SuspensionSpline::DeleteEntry);

NFS_BIND_CODE(0x006ae480, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionSpline, 0x08u>);
NFS_DIAGNOSTIC_CODE(0x006ae480, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionSpline, 0x08u>);
NFS_BIND_CODE(0x006ae490, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionSpline, 0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006ae490, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionSpline, 0x4cu>);
NFS_BIND_CODE(0x006ae4a0, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionSpline, 0x90u>);
NFS_DIAGNOSTIC_CODE(0x006ae4a0, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionSpline, 0x90u>);

NFS_BIND_CODE(0x006ae1d0, nfs::car::ReadSplineSuspensionListenerFloat<offsetof(nfs::car::SuspensionSpline, field_14c)>);
NFS_DIAGNOSTIC_CODE(0x006ae1d0, nfs::car::ReadSplineSuspensionListenerFloat<offsetof(nfs::car::SuspensionSpline, field_14c)>);

NFS_BIND_CODE(0x006ae1e0, nfs::car::ReadSplineSuspensionListenerFloat<offsetof(nfs::car::SuspensionSpline, field_15c)>);
NFS_DIAGNOSTIC_CODE(0x006ae1e0, nfs::car::ReadSplineSuspensionListenerFloat<offsetof(nfs::car::SuspensionSpline, field_15c)>);

NFS_BIND_CODE(0x006ae1f0, nfs::car::ReadSplineSuspensionListenerFloat<offsetof(nfs::car::SuspensionSpline, field_174)>);
NFS_DIAGNOSTIC_CODE(0x006ae1f0, nfs::car::ReadSplineSuspensionListenerFloat<offsetof(nfs::car::SuspensionSpline, field_174)>);
