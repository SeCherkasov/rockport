#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/online/quick_join_detail.h"

namespace nfs::frontend {
using namespace quick_join_detail;
namespace {
enum Message : unsigned {
    Activate = 0x0c407210u,
    Submit = 0x406415e3u,
    CancelConfirmation = 0x34dc1bcfu,
    Back = 0x911ab364u,
    AcceptConfirmation = 0xbb737c09u,
    OpenSelected = 0xe1fde1d1u,
};
}
void OnlineQuickJoinScreen::PublishFinished() {
    const char* const heldPackage = Package(this);
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(Engine()), Pointer(0x587c018bu), heldPackage, -4, 0xff);
}
void OnlineQuickJoinScreen::ConfirmJoin() {
    View(this)->joinRequested = 1;
    Profile()->transition = 2;
    PublishFinished();
}
void OnlineQuickJoinScreen::RequestJoin() {
    if (View(this)->joinRequested != 0) return;
    if ((Profile()->permissions & 0x40u) != 0) {
        ConfirmJoin();
        return;
    }
    View(this)->menu.base.field_c = 0;
    const char* const heldPackage = Package(this);
    const unsigned caption = FindOrFallback(0xd157c200u);
    PostWithFlag_598bb0(const_cast<char*>(heldPackage), Pointer(NFS_AT(sharedZeroSentinel)),
        Pointer(1), Pointer(0x417b2601u), Pointer(0x1a294dadu), Pointer(0xbb737c09u),
        Pointer(0x34dc1bcfu), Pointer(0x34dc1bcfu), nullptr, Pointer(caption), 0xd157c200u);
}
void OnlineQuickJoinScreen::OpenSelectedScreen(volatile unsigned& message, volatile unsigned& first,
                                               volatile unsigned& second, volatile unsigned& third) {
    unsigned target;
    if (View(this)->joinRequested != 0) {
        View(this)->joinRequested = 0;
        target = NFS_AT(rdata_0089DC98);
    } else {
        target = NFS_AT(rdata_0089B044);
    }
    third = 0;
    second = 0;
    first = 0;
    message = target;
    ::nfs::frontend::ScreenPackageStack::Switch(Engine(), Bytes(message), Pointer(first), Pointer(second),
                     static_cast<char>(third));
}
void OnlineQuickJoinScreen::HandleMessage(volatile unsigned& message, volatile unsigned& first,
                                          volatile unsigned& second, volatile unsigned& third) {
    const unsigned heldMessage = message;
    const unsigned heldFirst = first;
    const unsigned heldSecond = second;
    const unsigned heldThird = third;
    menu.HandleMessage(heldMessage, Pointer(heldFirst), heldSecond, heldThird);
    switch (heldMessage) {
    case Activate:
    case Submit:
        RequestJoin();
        break;
    case CancelConfirmation:
        View(this)->menu.base.field_c = 1;
        View(this)->joinRequested = 0;
        break;
    case Back:
        View(this)->joinRequested = 0;
        PublishFinished();
        break;
    case AcceptConfirmation:
        ConfirmJoin();
        break;
    case OpenSelected:
        OpenSelectedScreen(message, first, second, third);
        break;
    }
}
}  // namespace nfs::frontend
