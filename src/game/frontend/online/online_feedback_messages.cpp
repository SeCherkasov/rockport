#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/online/online_feedback_detail.h"
#include "game/string/string.h"
namespace nfs::frontend {
using namespace feedback_detail;
void OnlineFeedbackScreen::OpenResultDialog() {
    auto* const fields = static_cast<volatile OnlineFeedbackScreen*>(this);
    void* const heldDialog = fields->dialog;
    if (heldDialog != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(heldDialog);
        fields->dialog = nullptr;
    }
    const unsigned key = fields->errorCode != 0 ? 0x04984589u : 0xa19617bdu;
    const char* const package = Package(this);
    const unsigned text = FindOrFallback(key);
    ShowOneButton_598970(reinterpret_cast<unsigned>(package), NFS_AT(sharedZeroSentinel),
        1, 0x417b2601u, CloseResult, CloseResult, text, key);
}
unsigned OnlineFeedbackScreen::ReturnToFriendDialog(volatile FeedbackMessage& message) {
    auto* const fields = static_cast<volatile OnlineFeedbackScreen*>(this);
    if (fields->returnArmed == 0) return 0;
    ::nfs::frontend::ScreenPackageStack::Pop(Engine(), 1);
    fields->returnArmed = 0;
    char* const previous = reinterpret_cast<char*>(NFS_AT(bss_0091CAAC));
    if (str::Compare(previous, Empty()) != 0) str::Copy(previous, Empty());
    void* const engine = Engine();
    // 5600C5..5600DC rewrites the original four-word incoming packet.
    message.words[3] = 0xff;
    message.words[2] = 0xffffffffu;
    message.words[1] = NFS_AT(friendDialoguePackageName);
    message.words[0] = 0x7c42d6dbu;
    return ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(engine), reinterpret_cast<void*>(message.words[0]),
        reinterpret_cast<const char*>(message.words[1]), __builtin_bit_cast(int, message.words[2]),
        __builtin_bit_cast(int, message.words[3]));
}
unsigned OnlineFeedbackScreen::Notify(volatile FeedbackMessage& packet) {
    auto* const fields = static_cast<volatile OnlineFeedbackScreen*>(this);
    const unsigned char heldLocked = fields->locked;
    const unsigned message = packet.words[0];
    if (heldLocked != 0 && message != Return && message != CloseResult &&
        message != AllowWhileLocked && message != ArmReturn) return 0;
    switch (message) {
    case Submit: case SubmitAlternative: SubmitReport(); break;
    case ShowResult: OpenResultDialog(); break;
    case CloseResult: case MouseSubmit: {
        const char* const package = Package(this);
        if (message == MouseSubmit) fields->locked = 1;
        SelectChildByKey_524920(package, Key(0x47ff4e7cu), Key(0xde6eff34u), 1);
        break;
    }
    case ReportCompleted: {
        const char* const package = Package(this);
        void* const engine = Engine();
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(engine), reinterpret_cast<void*>(ShowResult),
            package, -1, 0xff);
        break;
    }
    case PreviousChoice: Step(-1); break;
    case NextChoice: Step(1); break;
    case SelectionChanged: SettleSelection(); break;
    case ArmReturn: fields->returnArmed = 1; break;
    case Return: return ReturnToFriendDialog(packet);
    default: break;
    }
    // Other arms have a native void contract; only the forwarding arm carries
    // the complete result of the original Emit tail target.
    return 0;
}
} // namespace nfs::frontend
