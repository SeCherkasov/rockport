#include "game/net/sessions/online_manager_storage.h"
#include "game/runtime/flow/manager.h"
#include "game/race/events/race_restart_storage.h"
#include "game/sim/cinematic_storage.h"
#include "core/hook.h"
#include "game/frontend/widgets/feng_hud.h"
#include "game/message/queues/actionqueue.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory { void* BumpAllocate(unsigned); }
namespace nfs::race { unsigned NFS_THISCALL Pending_735620(void*); }
namespace nfs::frontend {
bool ScreenIsUp_569bb0();
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const void* p, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(p)) + offset);
}
using WidgetUpdate = void NFS_THISCALL(void*, void*);
}
struct FEngHud::UpdateWork {
    FEngHud* self;
    volatile unsigned* incoming;
    void* player;
    volatile int eventStage;
};
void FEngHud::ReleaseUpdateEvent(void* payload) {
    auto& work = *static_cast<UpdateWork*>(payload);
    if (work.eventStage < 0) return;
    work.eventStage = -1;
    void* const block = reinterpret_cast<void*>(work.incoming[0]);
    CodeAt<void(void*, unsigned)>(0x00627420u)(block, 0xc);
}
void FEngHud::UpdateWidget(WidgetSlot slot, void* player, bool masked) {
    void* const widget = static_cast<volatile FEngHud*>(this)->*slot;
    if (widget == nullptr) return;
    if (masked) {
        // Preserve the native four reads before testing their combined mask.
        const unsigned enabledLow = At<Word>(widget, 0x20);
        const unsigned maskLow = At<Word>(widget, 0x18);
        const unsigned enabledHigh = At<Word>(widget, 0x24);
        const unsigned maskHigh = At<Word>(widget, 0x1c);
        if (((enabledLow & maskLow) | (enabledHigh & maskHigh)) == 0) return;
    }
    void* const table = At<Pointer>(widget, 0);
    reinterpret_cast<WidgetUpdate*>(At<Word>(table, 4))(widget, player);
}
void FEngHud::UpdateWidgets(void* player, unsigned low, unsigned high) {
    if ((low | high) != 0) {
        constexpr WidgetSlot fields[] = {
            &FEngHud::speedometer, &FEngHud::gaugeCluster, &FEngHud::field_2c8,
            &FEngHud::shiftLight, &FEngHud::minimap, &FEngHud::raceInformation,
            &FEngHud::leaderBoard, &FEngHud::field_300, &FEngHud::milestoneBoard,
            &FEngHud::field_308, &FEngHud::field_30c, &FEngHud::ctsPanel,
            &FEngHud::field_2d4, &FEngHud::field_2d8, &FEngHud::field_2e4,
            &FEngHud::speedbreaker, &FEngHud::field_324, &FEngHud::field_2ec,
            &FEngHud::field_2f0, &FEngHud::field_2dc, &FEngHud::field_2e0,
            &FEngHud::field_318, &FEngHud::radar, &FEngHud::eventIcons,
            &FEngHud::field_310,
        };
        for (WidgetSlot slot : fields) UpdateWidget(slot, player, true);
        UpdateWidget(&FEngHud::pendingNotice, player, false);
        UpdateWidget(&FEngHud::infractions, player, true);
        void* const state = At<Pointer>(reinterpret_cast<void*>(NFS_AT(bss_0091CB20)), 0);
        if (At<unsigned char>(state, 0x1f) != 0) At<unsigned char>(state, 0x2a) = 1;
    } else if (static_cast<unsigned char>(race::Pending_735620(
                   reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)))) != 0) {
        UpdateWidget(&FEngHud::field_318, player, false);
    }
}
void FEngHud::MaybeDismissFade(UpdateWork& work) {
    auto* const queue = reinterpret_cast<message::ActionQueue*>(
        reinterpret_cast<unsigned char*>(this) + 0x30);
    if (!queue->IsEnabled()) return;
    const unsigned mode = At<Word>(reinterpret_cast<void*>(NFS_AT(publishedGameFlow,
        __builtin_offsetof(copy::Bss_00925E70, field_20))), 0);
    if (mode == 4 || mode == 5 ||
        static_cast<volatile unsigned char&>(::nfs::race::RaceRestartPending()) != 0 ||
        At<Pointer>(reinterpret_cast<void*>(::nfs::sim::CinematicDirectorAddress()), 0) != nullptr ||
        !ScreenIsUp_569bb0()) return;
    void* const event = memory::BumpAllocate(0xc);
    work.incoming[0] = reinterpret_cast<unsigned>(event);
    work.eventStage = 0;
    if (event != nullptr) CodeAt<void NFS_THISCALL(void*, unsigned)>(0x00621e80u)(event, 0x014035fbu);
    work.eventStage = -1;
}
void FEngHud::RunUpdate(void* payload) {
    auto& work = *static_cast<UpdateWork*>(payload);
    FEngHud* const self = work.self;
    void* const player = work.player;
    const unsigned long long features = self->DetermineFeaturesForPlayer(player);
    const unsigned low = static_cast<unsigned>(features);
    const unsigned high = static_cast<unsigned>(features >> 32);
    if (low != static_cast<volatile FEngHud*>(self)->featureLow || high != static_cast<volatile FEngHud*>(self)->featureHigh)
        self->SetFeatures(low, high);
    self->MaybeDismissFade(work);
    self->SetWideScreenMode();
    self->UpdateWidgets(player, low, high);
    self->HandleInput(player);
}
void FEngHud::UpdateBorrowed(volatile unsigned* incoming) {
    void* const player = reinterpret_cast<void*>(incoming[0]);
    UpdateWork work{this, incoming, player, -1};
    platform::RunWithRuntimeCleanup(&RunUpdate, &ReleaseUpdateEvent, &work);
}
void FEngHud::Update(void* player) {
    volatile unsigned incoming[] = {reinterpret_cast<unsigned>(player)};
    UpdateBorrowed(incoming);
}
void __attribute__((noipa, force_align_arg_pointer))
FEngHud::UpdateBody(FEngHud* self, volatile unsigned* incoming) { self->UpdateBorrowed(incoming); }
// Native S4 remains writable; the second stack word is unread.
void NFS_THISCALL __attribute__((naked, noipa)) FEngHud::UpdateStorage(FEngHud*, void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : "i"(&FEngHud::UpdateBody) : "eax", "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058ca30, nfs::frontend::FEngHud::UpdateStorage);
NFS_DIAGNOSTIC_CODE(0x0058ca30, nfs::frontend::FEngHud::UpdateStorage);
