#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/messages/sms_message_detail.h"

namespace nfs::frontend {
using namespace sms_message_detail;
namespace {
enum class Message : unsigned {
    Read = 0x35f8620b,
    CallSender = 0xc519bfc3,
    ConfirmDelete = 0xc519bfc4,
    DeleteConfirmed = 0xd05fc3a3,
    Back = 0xe1fde1d1
};
}
void SMSMessageScreen::ShowDeleteDialog() {
    const char* const package = Package(this);
    PostLocalisedRecord_598c00(const_cast<char*>(package), Pointer(NFS_AT(rdata_0089736C)), Pointer(1),
        Pointer(0x70e01038), Pointer(0x417b25e4), Pointer(0xd05fc3a3), Pointer(0x34dc1bcf),
        Pointer(0x34dc1bcf), Pointer(1), 0x8c3c2171u);
}
void SMSMessageScreen::HandleMessage(unsigned message) {
    text.HandleMessage(message);
    switch (static_cast<Message>(message)) {
    case Message::CallSender:
        if (Classify_56d750(View(this)->message) == 0) return;
        StopSpeech();
        sweepK::MiscSpeech_SMSCellCall(At<unsigned char>(View(this)->message, 0));
        return;
    case Message::Read:
        if (Classify_56d750(View(this)->message) != 0) {
            SMSMessageRecord* const current = View(this)->message;
            if ((At<unsigned char>(current, 1) & 2u) != 0)
                sweepK::MiscSpeech_SMSCellCall(At<unsigned char>(current, 0));
        }
        At<unsigned char>(View(this)->message, 1) = 0;
        {
            SMSMessageRecord* const current = View(this)->message;
            const unsigned char flags = At<unsigned char>(current, 1);
            At<unsigned char>(current, 1) = static_cast<unsigned char>(flags | 4u);
        }
        return;
    case Message::ConfirmDelete:
        ShowDeleteDialog();
        return;
    case Message::DeleteConfirmed:
        At<unsigned char>(View(this)->message, 1) = 0;
        {
            const char* const package = Package(this);
            ScreenEventQueue::QueueForName(
                reinterpret_cast<const ScreenPackageStack*>(Engine()), Pointer(0x911ab364), package, -4,
                0xff);
        }
        return;
    case Message::Back:
        StopSpeech();
        ::nfs::frontend::ScreenPackageStack::Pop(Engine(), 1);
        return;
    }
}
} // namespace nfs::frontend
