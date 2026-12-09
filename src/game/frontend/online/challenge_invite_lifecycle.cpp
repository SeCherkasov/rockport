#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/online/challenge_invite_detail.h"
#include "platform/runtime_cleanup.h"
namespace nfs::frontend {
using namespace challenge_invite_detail;
struct OnlineChallengeInviteScreen::Lifetime {
    OnlineChallengeInviteScreen* screen;
    void* setup;
    bool baseArmed=false;
};
void OnlineChallengeInviteScreen::ReleaseBase(void* payload) {
    auto& state=*static_cast<Lifetime*>(payload);
    if(state.baseArmed) { state.baseArmed=false; state.screen->base.Destroy(); }
}
void OnlineChallengeInviteScreen::ConstructBody(void* payload) {
    auto& state=*static_cast<Lifetime*>(payload);
    auto* const screen=state.screen;
    screen->base.Initialize(state.setup);
    auto* const fields=static_cast<volatile OnlineChallengeInviteScreen*>(screen);
    fields->base.table=NFS_AT(rdata_0089CAA0,0x144);
    fields->dialog=nullptr;
    fields->leaving=0;
    fields->unk_34=0;
    fields->offered=0;
    fields->tearingDown=0;
    fields->awaitingSummary=0;
    fields->roomAlreadyOpen=0;
    state.baseArmed=true;
    screen->InitializeTitle();
    screen->Refill();
    state.baseArmed=false;
}
void OnlineChallengeInviteScreen::InitializeTitle() {
    auto* const fields=static_cast<volatile OnlineChallengeInviteScreen*>(this);
    unsigned title=0x2c119933u;
    if(Session()!=nullptr) {
        fields->awaitingSummary=1;
        if(At<unsigned char>(Session(),0x110)!=1) title=0x1a294dadu;
    } else {
        const unsigned name=Global<unsigned>(NFS_AT(bss_0091C340));
        void* const chat=sweep04::GetSingleton_79a9e0();
        fields->invitation=CodeAt<void* NFS_THISCALL(void*,void*,unsigned)>(0x007902f0u)(chat,reinterpret_cast<void*>(NFS_AT(bss_0091C39C)),name);
    }
    ::nfs::frontend::language::SetObjectTextKey(Package(fields),0xfb8b67d1u,title);
    ::nfs::frontend::language::SetObjectTextKey(Package(fields),0xf9363f30u,0x4f876b6fu);
    ::nfs::frontend::language::SetObjectTextKey(Package(fields),0xfde09072u,0x308db484u);
}
OnlineChallengeInviteScreen* OnlineChallengeInviteScreen::Initialize(void* setup) {
    Lifetime state{this,setup};
    platform::RunWithRuntimeCleanup(ConstructBody,ReleaseBase,&state);
    return this;
}
void OnlineChallengeInviteScreen::DestroyBody(void* payload) {
    auto& state=*static_cast<Lifetime*>(payload);
    auto* const fields=static_cast<volatile OnlineChallengeInviteScreen*>(state.screen);
    fields->base.table=NFS_AT(rdata_0089CAA0,0x144);
    void* const dialog=fields->dialog;
    state.baseArmed=true;
    fields->tearingDown=1;
    if(dialog!=nullptr) { ::nfs::frontend::OwnedDialogSession::Dismiss(dialog); fields->dialog=nullptr; }
    if(At<int>(SingletonAt9b4c08(),0xfc)==1 && At<void*>(SingletonAt9b4c08(),0xf8)!=nullptr)
        net::DropCallback_837090(At<void*>(SingletonAt9b4c08(),0xf8));
    state.baseArmed=false;
    state.screen->base.Destroy();
}
void OnlineChallengeInviteScreen::Destroy() {
    Lifetime state{this,nullptr};
    platform::RunWithRuntimeCleanup(DestroyBody,ReleaseBase,&state);
}
OnlineChallengeInviteScreen* OnlineChallengeInviteScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if((*reinterpret_cast<const volatile unsigned char*>(&flags)&1u)!=0) memory::runtime::Release(this);
    return this;
}
struct OnlineChallengeInviteScreen::Allocation {
    void* const volatile* setup;
    OnlineChallengeInviteScreen* block=nullptr;
    OnlineChallengeInviteScreen* result=nullptr;
    bool armed=false;
};
void OnlineChallengeInviteScreen::AllocateBody(void* payload) {
    auto& state=*static_cast<Allocation*>(payload);
    state.block=static_cast<OnlineChallengeInviteScreen*>(memory::runtime::Allocate(sizeof(OnlineChallengeInviteScreen)));
    state.armed=true;
    if(state.block!=nullptr) state.result=state.block->Initialize(*state.setup);
    state.armed=false;
}
void OnlineChallengeInviteScreen::ReleaseAllocation(void* payload) {
    auto& state=*static_cast<Allocation*>(payload);
    if(state.armed) {
        state.armed=false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
OnlineChallengeInviteScreen* OnlineChallengeInviteScreen::Create(void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody,ReleaseAllocation,&state);
    return state.result;
}
} // namespace nfs::frontend
