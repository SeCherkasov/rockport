#include "game/frontend/online/challenge_invite_detail.h"
namespace nfs::frontend {
using namespace challenge_invite_detail;
namespace {
enum class InvitationMessage:unsigned {
    Close=0x34dc1bec,Action=0x0c407210,SelectActions=0x35f8620b,
    OfferAccepted=0x4fbee42a,Decline=0x427304a6,Cancel=0x911ab364,
    Acknowledge=0x97c1b72f,SessionUpdated=0xc98356ba,FocusRoom=0xe1fde1d1,
    PendingInvitation=0xf9e94d58
};
enum class InvitationAction:unsigned { ConfirmLeave=0xb8a7c6ce,Leave=0xb8a7c6cd,JoinOrOffer=0xb8a7c6cc };
}
void OnlineChallengeInviteScreen::HandleMessage(unsigned message,unsigned payload,unsigned,unsigned) {
    auto* const fields=static_cast<volatile OnlineChallengeInviteScreen*>(this);
    switch(static_cast<InvitationMessage>(message)) {
    case InvitationMessage::Close:PostLeave();return;
    case InvitationMessage::Action:
        if(payload==0) return;
        switch(static_cast<InvitationAction>(At<unsigned>(reinterpret_cast<void*>(payload),0x10))) {
        case InvitationAction::ConfirmLeave:ConfirmLeave();return;
        case InvitationAction::Leave:LeaveSession(1);return;
        case InvitationAction::JoinOrOffer:ChooseJoinOrOffer();return;
        default:return;
        }
    case InvitationMessage::SelectActions:SelectInvitationActions();return;
    case InvitationMessage::OfferAccepted:
        fields->leaving=1;fields->offered=1;Global<unsigned char>(NFS_AT(bss_0091D261))=1;return;
    case InvitationMessage::Decline:LeaveSession(2);return;
    case InvitationMessage::Cancel: {
        PostLeave();fields->leaving=1;
        void* const session=Session();
        if(session!=nullptr) {memory::runtime::Release(session);Global<void*>(NFS_AT(bss_0091CACC))=nullptr;}
        return;
    }
    case InvitationMessage::Acknowledge:PostLeave();fields->leaving=1;return;
    case InvitationMessage::SessionUpdated:ReceiveSessionUpdate();return;
    case InvitationMessage::FocusRoom:FocusRoomAction();return;
    case InvitationMessage::PendingInvitation:ShowPendingInvitation();return;
    default:return;
    }
}
} // namespace nfs::frontend
