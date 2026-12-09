#include "game/net/sessions/online_manager_storage.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/containers/linked_list.h"
#include "game/containers/intrusive_list_disposal.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/edit_game_details.h"
#include "core/hook.h"

#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep13 { void* GetSingleton_79bac0(); }
namespace nfs::net { void NFS_THISCALL PublishLocked_799fe0(void*); }
namespace nfs::frontend {
struct EditGameDetails::Lifetime {
    EditGameDetails* screen;
    void* setup;
    volatile int stage = -1;
};
void EditGameDetails::ReleasePart(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const int stage = state.stage;
    state.stage = stage - 1;
    switch (stage) {
        case 5: reinterpret_cast<::nfs::containers::RingLinks*>(&state.screen->drags)->ClearRuntimeNodes(); break;
        case 4: reinterpret_cast<::nfs::containers::RingLinks*>(&state.screen->sprints)->ClearRuntimeNodes(); break;
        case 3: reinterpret_cast<::nfs::containers::RingLinks*>(&state.screen->circuits)->ClearRuntimeNodes(); break;
        case 2: reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&state.screen->modes)->Clear(); break;
        case 1: state.screen->options.Destroy(); break;
        case 0: state.screen->base.Destroy(); break;
    }
}
void EditGameDetails::UnwindLifetime(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    while (state.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleasePart, UnwindLifetime, payload);
}
void EditGameDetails::Construct(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    auto* const fields = static_cast<volatile EditGameDetails*>(screen);
    screen->base.Initialize(state.setup);
    const char* const package = fields->base.packageName;
    state.stage = 0;  // 54B36A: package load precedes the first credit.
    fields->base.table = NFS_AT(rdata_0089E8B8, 0xc);
    screen->options.Initialize(package, nullptr, nullptr, 1, 1, 0, 1);
    fields->modes.next = &screen->modes;
    fields->modes.previous = &screen->modes;
    fields->circuits.next = &screen->circuits;
    fields->circuits.previous = &screen->circuits;
    fields->sprints.next = &screen->sprints;
    fields->sprints.previous = &screen->sprints;
    fields->drags.next = &screen->drags;
    fields->drags.previous = &screen->drags;
    state.stage = 5;  // Native 54B3A9 arms all nonthrowing ring constructions.
    void* const lobby = sweep13::GetSingleton_79bac0();
    net::PersonaRecordCache::BeginSessionChanges(lobby);
    screen->SetupRows();
    state.stage = -1;
}
EditGameDetails* EditGameDetails::Initialize(void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(Construct, UnwindLifetime, &state);
    return this;
}

void EditGameDetails::ClearTrackChoices(OptionRowLink* head) {
    auto* fields = static_cast<volatile OptionRowLink*>(head);
    OptionRowLink* node = fields->next;
    while (node != head) {
        auto* links = static_cast<volatile OptionRowLink*>(node);
        OptionRowLink* next = links->next;
        OptionRowLink* previous = links->previous;
        static_cast<volatile OptionRowLink*>(previous)->next = next;
        static_cast<volatile OptionRowLink*>(next)->previous = previous;
        ::nfs::memory::runtime::Release(node);
        node = fields->next;
    }
}

void EditGameDetails::DestroyBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* screen = state.screen;
    auto* fields = static_cast<volatile EditGameDetails*>(screen);
    fields->base.table = NFS_AT(rdata_0089E8B8, 0xc);
    const unsigned publish = *reinterpret_cast<volatile const unsigned*>(NFS_AT(onlineManagerStorage));
    state.stage = 5;  // 54B40B: the guard read precedes all destruction credits.
    if (publish != 0) {
        using EndChanges = void NFS_THISCALL(void*);
        ::nfs::net::PersonaRecordCache::FinishSessionChanges(sweep13::GetSingleton_79bac0());
        net::PublishLocked_799fe0(sweep13::GetSingleton_79bac0());
    }
    // The three rings stay credited until all normal unlink/free loops finish.
    ClearTrackChoices(&screen->drags);
    ClearTrackChoices(&screen->sprints);
    ClearTrackChoices(&screen->circuits);
    state.stage = 1;
    reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&screen->modes)->Clear();
    state.stage = 0;
    screen->options.Destroy();
    state.stage = -1;
    screen->base.Destroy();
}

void EditGameDetails::Destroy() {
    Lifetime state{this, nullptr};
    platform::RunWithRuntimeCleanup(DestroyBody, UnwindLifetime, &state);
}
}  // namespace nfs::frontend

namespace nfs::frontend {
void NFS_THISCALL EditGameDetails::DestroyStorage(void* storage) {
    static_cast<EditGameDetails*>(storage)->Destroy();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054b3e0, nfs::frontend::EditGameDetails::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x0054b3e0, nfs::frontend::EditGameDetails::DestroyStorage);

NFS_BIND_CODE(0x005568f0,
    nfs::memory::DeleteOwnedStorage<0x005568f0, &nfs::frontend::EditGameDetails::DestroyStorage>);
NFS_DIAGNOSTIC_CODE(0x005568f0,
    nfs::memory::DeleteOwnedStorage<0x005568f0, &nfs::frontend::EditGameDetails::DestroyStorage>);
