#include "game/array/element_lifetime.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/frontend/screens/postraceresultsscreen.h"
#include "game/net/sessions/sessionrecords.h"
#include "game/net/rooms/lobbycore.h"
#include "game/containers/intrusive_list_disposal.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
int NFS_THISCALL Availability_78b260(void*);
void NFS_THISCALL Shut_79d750(void*);
}
namespace nfs::frontend {
namespace {
struct Destruction {
    PostRaceResultsScreen* screen;
    volatile int stage = -1;
};
void DestroyPanels(PostRaceResultsScreen* screen) {
    ::nfs::array::DestroyElements(screen->panels, sizeof(StatsPanel), 16,
                                  &StatsPanel::DestroyElement);
}
void ReleaseRemaining(void*);
void ReleaseOne(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    const int stage = state.stage;
    state.stage = stage - 1;
    if (stage == 2) state.screen->summary.Destroy();
    else if (stage == 1) DestroyPanels(state.screen);
    else if (stage == 0) state.screen->base.Destroy();
}
void ReleaseRemaining(void* payload) {
    if (static_cast<Destruction*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, payload);
}
void DestroyScreen(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    auto* const screen = state.screen;
    auto* const fields = static_cast<volatile PostRaceResultsScreen*>(screen);
    fields->base.table = NFS_AT(rdata_008A16D0, 0x38);
    const unsigned flags = static_cast<volatile post_race::Database*>(post_race::CurrentDatabase())->flags;
    // Native 58E146 arms summary/array/base only after the database flags load.
    state.stage = 2;
    if ((flags & 0x48u) != 0) {
        using StorePair = void NFS_THISCALL(void*, void*, void*);
        CodeAt<StorePair>(0x0078bba0u)(::nfs::net::RosterOwnerPrefix::Instance(), nullptr, nullptr);
        if (net::Availability_78b260(reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress())) == 0 &&
            static_cast<volatile post_race::Database*>(post_race::CurrentDatabase())->onlinePlayers >= 2) {
            net::Shut_79d750(::nfs::net::LobbyCore::Global());
        }
        const int dialog = fields->waitingDialog;
        if (dialog != 0) {
            OwnedDialogSession::Dismiss(reinterpret_cast<void*>(dialog));
            fields->waitingDialog = 0;
        }
        auto* const manager = *reinterpret_cast<unsigned char* const volatile*>(NFS_AT(bss_00919650, 0x40));
        *reinterpret_cast<volatile unsigned*>(manager + 0xcc) = 0x3f800000u;
    }
    // Retire each credit before entering its accepted destructor provider.
    state.stage = 1;
    fields->field_1ac = NFS_AT(rdata_008A15B4, 8);
    reinterpret_cast<containers::IntrusiveObjectList*>(&screen->field_1b0)->Clear();
    state.stage = 0;
    DestroyPanels(screen);
    state.stage = -1;
    screen->base.Destroy();
}
}  // namespace

// Whole58E110 (252B), own unwind map8D45AC: 2->1 summary,1->0 array,0->-1 base.
void PostRaceResultsScreen::Destroy() {
    Destruction state{this};
    platform::RunWithRuntimeCleanup(DestroyScreen, ReleaseRemaining, &state);
}
void NFS_THISCALL PostRaceResultsScreen::DestroyEntry(PostRaceResultsScreen* self) {
    self->Destroy();
}
PostRaceResultsScreen* PostRaceResultsScreen::Delete(
    PostRaceResultsScreen* self, const volatile unsigned& flags) {
    self->Destroy();
    // Native596488 reads original public S4 as a BYTE only after destruction.
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        memory::runtime::Release(self);
    }
    return self;
}
PostRaceResultsScreen* NFS_THISCALL PostRaceResultsScreen::DeleteStorage(
    PostRaceResultsScreen* self, unsigned flags) {
    return Delete(self, flags);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058e110, nfs::frontend::PostRaceResultsScreen::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0058e110, nfs::frontend::PostRaceResultsScreen::DestroyEntry);

NFS_BIND_CODE(0x00596480, nfs::frontend::PostRaceResultsScreen::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x00596480, nfs::frontend::PostRaceResultsScreen::DeleteStorage);
