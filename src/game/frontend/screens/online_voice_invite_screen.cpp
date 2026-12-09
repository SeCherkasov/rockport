#include "game/frontend/screens/online_voice_invite_screen.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "game/net/accounts/persona_record_cache.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* SingletonAt9b4c08();
void NFS_THISCALL PublishTalkScreenFields_5400b0(void*);
}
namespace nfs::net { void* NFS_THISCALL FindSlotByName_78c940(void*, const char*); }
namespace nfs::sweep13 { void* GetSingleton_796d30(); }

namespace nfs::frontend {
struct OnlineVoiceInviteScreen::Creation {
    void* const volatile* setup;
    OnlineVoiceInviteScreen* volatile block = nullptr;
    OnlineVoiceInviteScreen* result = nullptr;
    volatile bool credited = false;
};
void OnlineVoiceInviteScreen::ConstructAllocation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    auto* const block = static_cast<OnlineVoiceInviteScreen*>(memory::runtime::Allocate(0x44));
    state.block = block;
    state.credited = true;
    if (block != nullptr) {
        void* const setup = *state.setup;
        state.result = block->Initialize(setup);
    }
    state.credited = false;
}
void OnlineVoiceInviteScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (state.credited) {
        state.credited = false;
        memory::runtime::Release(state.block);
    }
}
OnlineVoiceInviteScreen* OnlineVoiceInviteScreen::CreateBorrowed(void* const volatile* setup) {
    Creation state{setup};
    platform::RunWithRuntimeCleanup(ConstructAllocation, ReleaseAllocation, &state);
    return state.result;
}
OnlineVoiceInviteScreen* OnlineVoiceInviteScreen::Create(void* setup) {
    return CreateBorrowed(reinterpret_cast<void* const volatile*>(&setup));
}
struct OnlineVoiceInviteScreen::Construction {
    OnlineVoiceInviteScreen* const screen;
    void* const setup;
    volatile bool baseCredit = false;
};
OnlineVoiceInviteScreen* OnlineVoiceInviteScreen::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup(InitializeOperation, ReleaseConstruction, &state);
    return this;
}
void OnlineVoiceInviteScreen::ReleaseConstruction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.baseCredit) {
        state.baseCredit = false;
        state.screen->base.Destroy();
    }
}
void OnlineVoiceInviteScreen::InitializeOperation(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const screen = state.screen;
    screen->base.Initialize(state.setup);
    auto* const fields = static_cast<volatile OnlineVoiceInviteScreen*>(screen);
    fields->base.table = NFS_AT(rdata_0089B32C, 8);
    fields->unk_2c = 0;
    fields->unk_30 = 0;
    fields->unk_31 = 0;
    fields->unk_38 = 0;
    fields->unk_39 = 0;
    state.baseCredit = true;
    fields->unk_3c = 0;
    fields->recipientSlot = net::FindSlotByName_78c940(SingletonAt9b4c08(),
        reinterpret_cast<const char*>(NFS_AT(bss_0091C39C)));
    // The original writes +3C again after the slot lookup.
    fields->unk_3c = 0;
    net::PersonaRecordCache::FindOrRequest(
        static_cast<net::PersonaRecordCache::Storage*>(::nfs::sweep13::GetSingleton_796d30()),
        reinterpret_cast<const char*>(NFS_AT(bss_0091C39C)), nullptr, screen);
    ::nfs::Named<void NFS_THISCALL(void*)>(&PublishTalkScreenFields_5400b0)(screen);
    state.baseCredit = false;
}
OnlineVoiceInviteScreen* NFS_THISCALL OnlineVoiceInviteScreen::InitializeStorage(
        OnlineVoiceInviteScreen* self, void* setup) {
    return self->Initialize(setup);
}
// Whole5142F0: the native tail forwards the accepted base's unsigned reply.
unsigned OnlineVoiceInviteScreen::Destroy() {
    static_cast<volatile OnlineVoiceInviteScreen*>(this)->base.table = NFS_AT(rdata_0089B32C, 8);
    return base.Destroy();
}
unsigned NFS_THISCALL OnlineVoiceInviteScreen::DestroyStorage(OnlineVoiceInviteScreen* self) {
    return self->Destroy();
}
OnlineVoiceInviteScreen* OnlineVoiceInviteScreen::DeleteBorrowed(
    OnlineVoiceInviteScreen* self, const volatile unsigned char* flags) {
    self->Destroy();
    // Whole524180 reads original public S4 BYTE only after destruction.
    if ((*flags & 1u) != 0) memory::runtime::Release(self);
    return self;
}
OnlineVoiceInviteScreen* NFS_THISCALL OnlineVoiceInviteScreen::DeleteStorage(
    OnlineVoiceInviteScreen* self, unsigned flags) {
    return DeleteBorrowed(self, reinterpret_cast<const volatile unsigned char*>(&flags));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00557cf0, nfs::frontend::OnlineVoiceInviteScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00557cf0, nfs::frontend::OnlineVoiceInviteScreen::Create);
NFS_BIND_CODE(0x0054ccf0, nfs::frontend::OnlineVoiceInviteScreen::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x0054ccf0, nfs::frontend::OnlineVoiceInviteScreen::InitializeStorage);

NFS_BIND_CODE(0x005142f0, nfs::frontend::OnlineVoiceInviteScreen::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x005142f0, nfs::frontend::OnlineVoiceInviteScreen::DestroyStorage);
NFS_BIND_CODE(0x00524180, nfs::frontend::OnlineVoiceInviteScreen::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x00524180, nfs::frontend::OnlineVoiceInviteScreen::DeleteStorage);
