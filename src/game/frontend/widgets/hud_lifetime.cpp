#include "core/hook.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/feng_hud.h"
#include "game/frontend/resources/hud_resource_manager.h"
#include "game/message/queues/actionqueue.h"
#include "game/memory/runtime_memory.h"
#include "game/stl/vectors/releasevectorstorage.h"
#include "game/sim/interface_registry.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(base)) + offset);
}
void* Offset(void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}
void DeleteWidget(void* widget) {
    if (widget == nullptr) return;
    using Delete = void NFS_THISCALL(void*, unsigned);
    void* const table = At<Pointer>(widget, 0);
    auto* const destroy = *reinterpret_cast<Delete* volatile*>(table);
    destroy(widget, 1u);
}
// Native unwind action0 masks the adjusted registry pointer for null self.
void* __attribute__((noipa)) OwnedRegistry(void* self) {
    return self != nullptr ? Offset(self, 8) : nullptr;
}
}

struct FEngHud::Destruction {
    FEngHud* self;
    volatile int stage;
};
void FEngHud::ReleaseDestructionStage(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    const int stage = work.stage;
    // Consume the credit before a cleanup can throw: native predecessors2→1→0→−1.
    work.stage = stage - 1;
    if (stage == 2) {
        static_cast<message::ActionQueue*>(Offset(work.self, 0x30))->Destroy();
    } else if (stage == 1) {
        CodeAt<void NFS_THISCALL(void*)>(0x0059c9d0u)(work.self);
    } else if (stage == 0) {
        stl::ReleaseFastEightByteVectorStorage(OwnedRegistry(work.self));
    }
}
void FEngHud::UnwindDestruction(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    while (work.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseDestructionStage, UnwindDestruction, payload);
    }
}
void FEngHud::ReleaseWidgets(Destruction& work) {
    // The next pointer is read before the previous slot is cleared. Callbacks
    // can change later slots; none of their values are cached across callbacks.
    constexpr WidgetSlot widgets[] = {
        &FEngHud::speedometer, &FEngHud::gaugeCluster, &FEngHud::field_2c8,
        &FEngHud::shiftLight, &FEngHud::field_2dc, &FEngHud::field_2e0,
        &FEngHud::field_2e4, &FEngHud::speedbreaker, &FEngHud::field_2ec,
        &FEngHud::field_2f0, &FEngHud::raceInformation, &FEngHud::leaderBoard,
        &FEngHud::field_300, &FEngHud::milestoneBoard, &FEngHud::field_308,
        &FEngHud::field_30c, &FEngHud::ctsPanel, &FEngHud::field_2d4,
        &FEngHud::field_2d8, &FEngHud::field_310, &FEngHud::pendingNotice,
        &FEngHud::field_318, &FEngHud::radar,
    };
    void* widget = (static_cast<volatile FEngHud*>(this)->*widgets[0]);
    work.stage = 2;
    for (unsigned i = 0; i + 1 < sizeof(widgets) / sizeof(widgets[0]); ++i) {
        DeleteWidget(widget);
        widget = (static_cast<volatile FEngHud*>(this)->*widgets[i + 1]);
        (static_cast<volatile FEngHud*>(this)->*widgets[i]) = nullptr;
    }
    // +31C is the one conditional store, preceding the read of +320.
    if (widget != nullptr) {
        DeleteWidget(widget);
        static_cast<volatile FEngHud*>(this)->radar = nullptr;
    }
    constexpr WidgetSlot tail[] = {
        &FEngHud::minimap, &FEngHud::field_324, &FEngHud::eventIcons,
        &FEngHud::infractions,
    };
    widget = (static_cast<volatile FEngHud*>(this)->*tail[0]);
    for (unsigned i = 0; i + 1 < sizeof(tail) / sizeof(tail[0]); ++i) {
        DeleteWidget(widget);
        widget = (static_cast<volatile FEngHud*>(this)->*tail[i + 1]);
        (static_cast<volatile FEngHud*>(this)->*tail[i]) = nullptr;
    }
    DeleteWidget(widget);
    const char* const screen = static_cast<volatile FEngHud*>(this)->screen;
    static_cast<volatile FEngHud*>(this)->infractions = nullptr;
    ScreenPackageStack::Current()->PopUncontrolledPackage(screen);
    const int kind = static_cast<volatile FEngHud*>(this)->kind;
    if (kind != 4 && kind != 6) {
        HudResourceManager::Shared().Unload();
    }
}
void FEngHud::ReleaseInfrastructure(Destruction& work) {
    work.stage = 1;
    static_cast<message::ActionQueue*>(Offset(this, 0x30))->Destroy();
    void* const registry = Offset(this, 8);
    work.stage = 0;
    At<Word>(this, 0) = NFS_AT(rdata_008A1E80, 8);
    CodeAt<void NFS_THISCALL(void*)>(0x005948b0u)(registry);
    void* const owner = At<Pointer>(this, 4);
    At<Word>(this, 0) = NFS_AT(sharedUnitAndBaseInterface, 4);
    static_cast<sim::InterfaceRegistry*>(owner)->Remove(this);
    work.stage = -1;
    ::nfs::stl::ReleaseFastEightByteVectorStorage(registry);
}
void FEngHud::DestroyHud(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    FEngHud* const self = work.self;
    At<Word>(self, 0) = NFS_AT(rdata_008A2538);
    self->ReleaseWidgets(work);
    self->ReleaseInfrastructure(work);
}
void FEngHud::Destroy() {
    Destruction work{this, -1};
    platform::RunWithRuntimeCleanup(DestroyHud, UnwindDestruction, &work);
}
FEngHud* FEngHud::DeleteBorrowed(const volatile unsigned& flags) {
    Destroy();
    // Native5A6E08 reads the actual incoming flags byte after destruction.
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}

FEngHud* FEngHud::Delete(unsigned flags) { return DeleteBorrowed(flags); }
void NFS_THISCALL FEngHud::DestroyStorage(FEngHud* self) { self->Destroy(); }
FEngHud* __attribute__((noipa, force_align_arg_pointer))
FEngHud::DeleteBody(FEngHud* self, const volatile unsigned* flags) { return self->DeleteBorrowed(*flags); }
FEngHud* NFS_THISCALL __attribute__((naked, noipa)) FEngHud::DeleteStorage(FEngHud*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&FEngHud::DeleteBody) : "eax", "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a0910, nfs::frontend::FEngHud::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x005a0910, nfs::frontend::FEngHud::DestroyStorage);
NFS_BIND_CODE(0x005a6e00, nfs::frontend::FEngHud::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x005a6e00, nfs::frontend::FEngHud::DeleteStorage);
