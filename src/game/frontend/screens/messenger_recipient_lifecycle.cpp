#include "game/frontend/screens/messenger_recipient_screen.h"

#include "core/hook.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
struct Construction {
    MessengerRecipientScreen* screen;
    void* setup;
    volatile int stage = -1;
};
void ReleasePart(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    const int stage = state.stage;
    state.stage = stage - 1;
    if (stage == 1) state.screen->recipients.Destroy();
    else state.screen->base.Destroy();
}
void UnwindConstruction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    // A throwing member cleanup still owes the native stage-0 base cleanup.
    while (state.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleasePart, UnwindConstruction, payload);
}
void Construct(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const screen = state.screen;
    auto* const fields = static_cast<volatile MessengerRecipientScreen*>(screen);
    screen->base.Initialize(state.setup);
    const char* const package = fields->base.packageName;
    state.stage = 0;  // 54D1F2, before the derived table and waiting byte.
    fields->base.table = NFS_AT(rdata_0089E29C, 4);
    fields->waiting = 0;
    const char* const slider = reinterpret_cast<const char*>(NFS_AT(rdata_0089E490));
    screen->recipients.Initialize(package, slider, slider, 1, 1, 0, 1);
    fields->firstRecipient = 0;
    fields->recipientCount = 0;
    state.stage = 1;  // 54D212, after both cursor/count stores.
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0091C2F8)) = 0;
    screen->BuildVisibleRows();
    screen->RebuildRecipients();
    fields->recipients.unk_ac = 1;
    state.stage = -1;
}
struct Destruction {
    MessengerRecipientScreen* screen;
    volatile bool baseArmed = false;
};
void ReleaseBase(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    if (state.baseArmed) {
        state.baseArmed = false;
        state.screen->base.Destroy();
    }
}
void DestroyBody(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    static_cast<volatile MessengerRecipientScreen*>(state.screen)->base.table = NFS_AT(rdata_0089E29C, 4);
    state.baseArmed = true;
    state.screen->recipients.Destroy();
    ReleaseBase(payload);
}

__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL DestroyMessengerRecipient(MessengerRecipientScreen* screen) {
    screen->Destroy();
}

__attribute__((naked, noipa))
MessengerRecipientScreen* NFS_THISCALL DeleteMessengerRecipient(MessengerRecipientScreen*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(
        &DestroyMessengerRecipient, &memory::runtime::ReleaseUnspecified);
}
}
MessengerRecipientScreen* MessengerRecipientScreen::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup(Construct, UnwindConstruction, &state);
    return this;
}
void MessengerRecipientScreen::Destroy() {
    Destruction state{this};
    platform::RunWithRuntimeCleanup(DestroyBody, ReleaseBase, &state);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054d250, nfs::frontend::DeleteMessengerRecipient);
NFS_DIAGNOSTIC_CODE(0x0054d250, nfs::frontend::DeleteMessengerRecipient);
