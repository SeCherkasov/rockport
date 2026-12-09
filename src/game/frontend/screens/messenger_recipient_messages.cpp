#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/messenger_recipient_screen.h"

#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net { void NFS_THISCALL ReleaseLocked_78c640(void*); }
namespace nfs::frontend {
void* SingletonAt9b4c08();
void NFS_THISCALL StepListPointer_5a5540(void*);
namespace {
void* ScreenStack() { return *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController)); }
}
void MessengerRecipientScreen::LeaveRecipientList() {
    const char* const package = static_cast<volatile MessengerRecipientScreen*>(this)->base.packageName;
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(ScreenStack()), 0x587c018bu,
        static_cast<const char*>(static_cast<const void*>(package)), -4, 0xff);
}
void MessengerRecipientScreen::OpenMessenger() {
    ::nfs::frontend::ScreenPackageStack::Pop(ScreenStack(), 1);
    if (*reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0091C2F8)) != 0) {
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(ScreenStack()), 0x64,
            reinterpret_cast<const char*>(NFS_AT(rdata_0089DDF4)), -1, 0xff);
    }
}
void MessengerRecipientScreen::HandleMessage(unsigned message) {
    auto* const fields = static_cast<volatile MessengerRecipientScreen*>(this);
    switch (message) {
    case 0x72619778u:
        recipients.Previous();
        return;
    case 0x406415e3u:
        if (fields->recipientCount != 0) {
            // Publication borrows the selected datum's name, including the
            // native null+18 continuation. There is no copy or extra guard.
            const unsigned datum = reinterpret_cast<unsigned>(fields->recipients.selectedDatum);
            *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0091C2F8)) = datum + 0x18u;
        }
        [[fallthrough]];
    case 0x911ab364u:
        LeaveRecipientList();
        return;
    case 0x35f8620bu: {
        OptionRow* const row = fields->recipients.selectedRow;
        if (row != nullptr) row->SelectScript(0x249db7b7u);
        return;
    }
    case 0x911c0a4bu:
        recipients.Next();
        return;
    case 0xc98356bau:
        net::ReleaseLocked_78c640(SingletonAt9b4c08());
        if (fields->waiting != 0) {
            ::nfs::frontend::ScreenPackageStack::Pop(ScreenStack(), 1);
            fields->waiting = 0;
        }
        StepListPointer_5a5540(&recipients);
        return;
    case 0xe1fde1d1u:
        OpenMessenger();
        return;
    default:
        return;
    }
}
}  // namespace nfs::frontend
