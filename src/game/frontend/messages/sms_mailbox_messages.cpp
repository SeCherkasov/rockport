#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_presence.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/messages/sms_mailbox_detail.h"

#include "game/frontend/engine/fengine.h"

namespace nfs::str {
unsigned HashUpperUnsigned(const char*);
unsigned Hash(const char*);
}
namespace nfs::frontend {
namespace {
using namespace sms_detail;
// Message names describe the proved branches, rather than a wider input scheme.
enum class MailboxMessage : unsigned {
    Read = 0x1fab5998u,
    Cancel = 0x34dc1bcfu,
    ActivateSelection = 0x0c407210u,
    RefreshReady = 0x35f8620bu,
    SelectionChanged = 0x72619778u,
    SelectionMoved = 0x911c0a4bu,
    RecordChanged = 0x775ce5dfu,
    Leave = 0x911ab364u,
    DeletePrompt = 0xc519bfc4u,
    Toggle = 0xb5971bf1u,
    SwitchCategory = 0x9120409eu,
    Update = 0xc98356bau,
    ConfirmDelete = 0xd05fc3a3u,
    SelectionComplete = 0xe1fde1d1u
};
using Show = void NFS_THISCALL(void*, unsigned char*, void*, void*, char);
}
using namespace sms_detail;
void SmsMailboxScreen::AnnounceMailbox() {
    void* const settings = Global<void*>(NFS_AT(bss_0091CB20));
    if (At<unsigned char>(settings, 0x1e) == 0 &&
        At<unsigned char>(settings, 0x1f) == 0) return;
    auto* const fields = static_cast<volatile SmsMailboxScreen*>(this);
    const char* const name = fields->base.packageName;
    void* const engine = Engine();
    const unsigned hide = str::HashUpperUnsigned(Text(NFS_AT(rdata_0089B6F8)));
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(engine), reinterpret_cast<void*>(hide), name, -4, 0xff);
    void* const mailboxEngine = Engine();
    const unsigned mailbox = str::HashUpperUnsigned(Text(NFS_AT(rdata_0089B708)));
    auto* const root = static_cast<unsigned char*>(At<void*>(mailboxEngine, 0));
    void* const list = root + 0xd8;
    if (list != nullptr) {
        void* node = At<void*>(list, 8);
        while (node != nullptr) {
            static_cast<FEngine*>(At<void*>(mailboxEngine, 0))->QueueMessage(
                reinterpret_cast<void*>(mailbox), nullptr, node,
                reinterpret_cast<void*>(0xfffffffcu), nullptr);
            node = At<void*>(node, 4);
        }
    }
}
void SmsMailboxScreen::PostReadAction() {
    const char* const name = static_cast<volatile SmsMailboxScreen*>(this)->base.packageName;
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(Engine()), 0x8cb81f09u, name, -4, 0xff);
}
void SmsMailboxScreen::SelectReadAction() {
    const char* const name = static_cast<volatile SmsMailboxScreen*>(this)->base.packageName;
    const unsigned read = str::Hash(Text(NFS_AT(rdata_0089EBB8)));
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(name, 0x47ff4e7cu, read, 1);
}
void SmsMailboxScreen::ShowSelectedMessage() {
    SmsRecord* const record = SelectedRecord();
    ::nfs::frontend::ScreenPackageStack::PushAs<Show>(Engine(), reinterpret_cast<unsigned char*>(NFS_AT(rdata_008973F4)), record, nullptr, 0);
}
void SmsMailboxScreen::RememberSelection() {
    auto* const fields = static_cast<volatile SmsMailboxScreen*>(this);
    void* const selected = fields->messages.selected;
    if (selected == nullptr) return;
    if (fields->careerCategory != 0)
        fields->selectedCareer = At<unsigned char>(At<void*>(selected, 0x18), 0);
    else
        fields->selectedOther = At<unsigned char>(At<void*>(selected, 0x18), 0);
}
void SmsMailboxScreen::RefreshReaderState() {
    auto* const fields = static_cast<volatile SmsMailboxScreen*>(this);
    fields->readerVisible = NameExists_516b50(Engine(), Text(NFS_AT(rdata_00897380)));
    if (fields->readerVisible != 0 || fields->refreshPending == 0) return;
    if (SelectedRecord() != nullptr && fields->openRequestedRecord != 0) {
        SelectReadAction();
        ShowSelectedMessage();
    }
    fields->refreshPending = 0;
}
bool SmsMailboxScreen::HandleMessage(unsigned message, unsigned second,
                                     unsigned third, unsigned fourth,
                                     volatile unsigned* originalPacket) {
    // Native holds the message while the base receives copies of all four cells.
    ArrayScroller::DispatchFromOwner(this, message, second, third, fourth);
    auto* const fields = static_cast<volatile SmsMailboxScreen*>(this);
    switch (static_cast<MailboxMessage>(message)) {
    case MailboxMessage::Read:
    case MailboxMessage::Cancel:
        PostReadAction();
        break;
    case MailboxMessage::ActivateSelection:
        if (fields->messages.selected == nullptr) {
            PostReadAction();
        } else {
            fields->pendingAction = message;
            SelectReadAction();
        }
        break;
    case MailboxMessage::RefreshReady:
        fields->refreshPending = 1;
        break;
    case MailboxMessage::SelectionChanged:
    case MailboxMessage::SelectionMoved:
        RememberSelection();
        break;
    case MailboxMessage::RecordChanged:
        if (At<unsigned char>(SelectedRecord(), 0) == 0xff) fields->selectedIds = 0xffff;
        Rebuild();
        break;
    case MailboxMessage::Leave:
        fields->pendingAction = message;
        ::nfs::frontend::ScreenPackageStack::Pop(Engine(), 0);
        break;
    case MailboxMessage::DeletePrompt: {
        SmsRecord* const record = SelectedRecord();
        if (record == nullptr || At<unsigned char>(record, 0) == 0xff) {
            PostReadAction();
            break;
        }
        using Dialog = void(void*, const char*, unsigned, unsigned, unsigned,
                            unsigned, unsigned, unsigned, unsigned, unsigned);
        CodeAt<Dialog>(0x00598c00u)(const_cast<char*>(fields->base.packageName),
            Text(NFS_AT(rdata_0089736C)), 1, 0x70e01038u, 0x417b25e4u,
            0xd05fc3a3u, 0x34dc1bcfu, 0x34dc1bcfu, 1, 0x8c3c2171u);
        break;
    }
    case MailboxMessage::Toggle:
    case MailboxMessage::SwitchCategory:
        ToggleCategory();
        break;
    case MailboxMessage::Update:
        RefreshReaderState();
        break;
    case MailboxMessage::ConfirmDelete: {
        PostReadAction();
        void* const selected = fields->messages.selected;
        if (selected != nullptr) {
            At<unsigned char>(At<void*>(selected, 0x18), 1) = 0;
            Rebuild();
        }
        break;
    }
    case MailboxMessage::SelectionComplete:
        if (fields->pendingAction == static_cast<unsigned>(MailboxMessage::ActivateSelection) &&
            fields->messages.selected != nullptr) {
            // Native tail reuses all four original words, before the provider.
            originalPacket[3] = 0;
            originalPacket[2] = 0;
            originalPacket[1] = PointerBits(SelectedRecord());
            originalPacket[0] = NFS_AT(rdata_008973F4);
            return true;
        }
        break;
    }
    return false;
}

}  // namespace nfs::frontend
