#include "core/original_data/shared/online_mixed_operands.h"
#include "game/net/sessions/runtime_storage.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/frontend/widgets/feobject.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/online/challenge_invite_detail.h"
namespace nfs::frontend {
using namespace challenge_invite_detail;
void OnlineChallengeInviteScreen::ConfirmLeave() {
    char text[0x200]={};
    const char* const format=Text(0x8d0a8371);
    str::FormatIgnoringSize(text,sizeof(text),format,reinterpret_cast<void*>(NFS_AT(bss_0091C39C)));
    PostWithFlag_598bb0(Package(this),const_cast<char*>(Empty()),reinterpret_cast<void*>(1),reinterpret_cast<void*>(0x70e01038),reinterpret_cast<void*>(0x417b25e4),reinterpret_cast<void*>(0x427304a6),reinterpret_cast<void*>(-1),reinterpret_cast<void*>(-1),reinterpret_cast<void*>(1),text);
}
void OnlineChallengeInviteScreen::PostLeave() {
    const char* const package=static_cast<const volatile OnlineChallengeInviteScreen*>(this)->base.packageName;
    Emit(0x587c018b,package,-4);
}
void OnlineChallengeInviteScreen::FinishIfEmpty() {
    void* const list=sweep04::GetSingleton_79a9e0();
    if(stl::RingPositionOf(static_cast<unsigned char*>(list)+0x10,nullptr)==0) ToggleInvitations();
}
void OnlineChallengeInviteScreen::LeaveSession(unsigned kind) {
    auto* const fields=static_cast<volatile OnlineChallengeInviteScreen*>(this);
    void* session=Session();
    if(session==nullptr) {
        void* const invitation=fields->invitation;
        void* const owner=At<void*>(invitation,8);
        void* const name=static_cast<unsigned char*>(invitation)+0xc;
        void* const list=sweep04::GetSingleton_79a9e0();
        CodeAt<void NFS_THISCALL(void*,void*,void*,int)>(0x00798380)(list,name,owner,static_cast<int>(kind));
    } else {
        if(kind==1 && At<unsigned char>(session,0x110)!=0) {
            void* const lobby=SingletonAt9b4c08();
            sweep17::SendMessage_838360(At<void*>(lobby,0xf8),reinterpret_cast<void*>(NFS_AT(bss_0091C39C)),1,nullptr,nullptr);
            session=Session();
        }
        memory::runtime::Release(session);
        Global<void*>(NFS_AT(bss_0091CACC))=nullptr;
    }
    if(kind==2) {
        void* const lobby=SingletonAt9b4c08();
        net::RequestCompletionSession::SendCheckedRequest(static_cast<net::RequestCompletionSession*>(At<void*>(lobby,0xf8)),reinterpret_cast<void*>(NFS_AT(bss_0091C39C)),nullptr,nullptr);
    }
    PostLeave();
    Global<unsigned>(NFS_AT(challengeInvitationPending))=0;
    if(kind==2) {
        fields->leaving=1;
        fields->offered=0;
        Global<unsigned char>(NFS_AT(bss_0091D261))=0;
    }
    FinishIfEmpty();
}
void OnlineChallengeInviteScreen::ChooseJoinOrOffer() {
    auto* const fields=static_cast<volatile OnlineChallengeInviteScreen*>(this);
    void* const session=Session();
    const bool offer=session==nullptr?Global<unsigned>(NFS_AT(bss_0091C344))==0:
        At<unsigned char>(session,0x110)==1 && (Global<unsigned>(NFS_AT(bss_0091C390))&0x400000)==0;
    if(!offer) {
        if(NameExists_516b50(Engine(),reinterpret_cast<const char*>(NFS_AT(rdata_0089AE20)))) {
            fields->roomAlreadyOpen=1;
            return;
        }
        const char* const package=fields->base.packageName;
        Emit(0x4fbee42a,package,-1);
    } else {
        void* const package=Package(fields);
        fields->leaving=0;
        PostLocalisedText_598a60(package,const_cast<char*>(Empty()),reinterpret_cast<void*>(1),reinterpret_cast<void*>(0x417b2601),reinterpret_cast<void*>(0x97c1b72f),0x88a7cf05);
    }
    Global<unsigned>(NFS_AT(challengeInvitationPending))=0;
    ToggleInvitations();
}
void OnlineChallengeInviteScreen::SelectInvitationActions() {
    Select(reinterpret_cast<const char*>(NFS_AT(rdata_0089DDF4)),0x47ff4e7c,0x9e99);
    Select(reinterpret_cast<const char*>(NFS_AT(friendDialoguePackageName)),0x47ff4e7c,0x9e99);
    const auto* const fields=static_cast<const volatile OnlineChallengeInviteScreen*>(this);
    SelectAttachedByKey_515e90(fields->base.packageName,reinterpret_cast<const void*>(0xb8a7c6cd));
    Select(fields->base.packageName,0xb8a7c6cd,0x249db7b7);
}
void OnlineChallengeInviteScreen::ReceiveSessionUpdate() {
    auto* const fields=static_cast<volatile OnlineChallengeInviteScreen*>(this);
    if(fields->awaitingSummary!=0) {
        void* const list=sweep13::GetSingleton_79bac0();
        const int count=CodeAt<int NFS_THISCALL(void*)>(0x0078be30)(list);
        for(int index=0;index<count;++index) {
            void* const held=sweep13::GetSingleton_79bac0();
            void* const element=net::LockedElementAt_7908d0(held,index);
            const char* const left=static_cast<const char*>(element)+0x28;
            const char* const right=static_cast<const char*>(Session())+0x4c;
            if(str::Compare(left,right)==0) { LoadSummary();fields->awaitingSummary=0; }
        }
    }
    net::ReleaseLocked_78c640(SingletonAt9b4c08());
    if(fields->leaving==0) return;
    ::nfs::frontend::ScreenPackageStack::Pop(Engine(),1);
    static_cast<volatile unsigned&>(::nfs::frontend::OnlineContactUiState::RefreshPending()) = 1;
    const bool offered=fields->offered!=0;
    fields->leaving=0;
    Emit(offered?0x4fbee42a:0x34dc1bec,reinterpret_cast<const char*>(NFS_AT(friendDialoguePackageName)),-1);
    if(!offered && fields->roomAlreadyOpen!=0)
        CodeAt<void*(void*,void*,void*,unsigned)>(0x00598700)(Package(fields),const_cast<char*>(Empty()),reinterpret_cast<void*>(1),0x09bc569a);
}
void OnlineChallengeInviteScreen::FocusRoomAction() {
    void* const owner=LookupName(Engine(),reinterpret_cast<const char*>(NFS_AT(friendDialoguePackageName)));
    if(owner!=nullptr) {
        void* const entry=FindByMatcher(owner,reinterpret_cast<const void*>(0x47ff4e7c));
        if(entry!=nullptr) {
            void* const child=static_cast<::nfs::frontend::FEObject*>(entry)->FindScript(reinterpret_cast<const void*>(0x6ebbfb68));
            if(child!=nullptr) { static_cast<::nfs::frontend::FEObject*>(entry)->MakeScriptCurrent(child,0);At<unsigned>(child,0x10)=0; }
        }
    }
    static_cast<volatile OnlineChallengeInviteScreen*>(this)->leaving=1;
}
void OnlineChallengeInviteScreen::ShowPendingInvitation() {
    if(Global<int>(NFS_AT(challengeInvitationPending))<=0) return;
    char text[0x80];
    const char* const format=Text(0xc9e362a2);
    str::FormatIgnoringSize(text,sizeof(text),format,reinterpret_cast<void*>(NFS_AT(bss_0091C39C)));
    CodeAt<void*(void*,void*,void*,void*,void*,void*,void*)>(0x00598970)(Package(this),const_cast<char*>(Empty()),reinterpret_cast<void*>(1),reinterpret_cast<void*>(0x417b2601),reinterpret_cast<void*>(0xe1fde1d1),reinterpret_cast<void*>(0xe1fde1d1),text);
}
} // namespace nfs::frontend
