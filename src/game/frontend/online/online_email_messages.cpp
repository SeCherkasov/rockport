#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/online/online_email_detail.h"
#include "core/fill.h"

namespace nfs::frontend {
using namespace online_email_detail;
namespace {
enum class Message : unsigned {
    Activate = 0x0c407210u,
    RestoreInputFocus = 0x3098bf25u,
    SubmitInput = 0x406415e3u,
    CommitInput = 0x81017864u,
    ClearInput = 0x911ab364u,
    RefreshInput = 0xc9d30688u,
    RefreshSelection = 0xda5b8712u,
    InformationSharing = 0xe1fde1d1u,
};
}
void online_email_detail::BroadcastContactChanged(EngineOwner* heldOwner) {
    FEngine* const heldEngine = static_cast<volatile EngineOwner*>(heldOwner)->engine;
    // The native ADD tests the wrapped integer address, including -0xD8.
    const unsigned list = reinterpret_cast<unsigned>(heldEngine) + offsetof(FEngine, activePackages);
    if (list == 0) return;
    FEPackage* node = reinterpret_cast<volatile FEPackageList*>(list)->head;
    while (node != nullptr) {
        FEngine* const freshEngine = static_cast<volatile EngineOwner*>(heldOwner)->engine;
        freshEngine->QueueMessage(Pointer(0x587c018bu), nullptr, node, Pointer(0xfffffffcu), nullptr);
        node = static_cast<volatile FEPackage*>(node)->next;
    }
}
void OnlineEmailEntryScreen::FocusInput() {
    const char* const package = Package(this);
    EngineOwner* const heldEngine = Engine();
    void* const input = SelectByName(package, Pointer(kInputKey));
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(heldEngine), Pointer(0xabc08912u), package,
        reinterpret_cast<int>(input));
}
void OnlineEmailEntryScreen::ValidateInput(void* target) {
    if (target == nullptr || static_cast<volatile MessageTarget*>(target)->key != kInputKey) return;
    if (!CheckAtAndDot_512ae0(Input()->email)) {
        const char* const package = Package(this);
        const unsigned text = FindOrFallback(0x34d83742u);
        ShowOneButton_598970(reinterpret_cast<unsigned>(package), NFS_AT(sharedZeroSentinel), 1,
                              0x417b2601u, 0x3098bf25u, 0x3098bf25u, text, 0x34d83742u);
        return;
    }
    EngineOwner* const heldEngine = Engine();
    Global<unsigned char>(NFS_AT(bss_0091CA6E)) = 1;
    Global<unsigned char>(NFS_AT(bss_0091CA6C)) = 1;
    BroadcastContactChanged(heldEngine);
}
void OnlineEmailEntryScreen::CommitInput() {
    const char* const source = Input()->email;
    SavedContact* const profile = Global<SavedContact*>(NFS_AT(bss_0091CF90));
    str::Copy(profile->email, source);
}
void OnlineEmailEntryScreen::ClearInput() {
    char* const email = Input()->email;
    Global<unsigned char>(NFS_AT(bss_0091CA6D)) = 1;
    FillWords(email, 0, 0x10);
    BroadcastContactChanged(Engine());
}
void OnlineEmailEntryScreen::OpenInformationSharing(volatile unsigned& message, volatile unsigned& first,
                                               volatile unsigned& second, volatile unsigned& third) {
    // 534D9B..534DB9 reuses the true four-word incoming packet, in this order.
    third = 0;
    second = 0;
    first = 0;
    message = Global<unsigned>(NFS_AT(data_008F326C));
    ::nfs::frontend::ScreenPackageStack::Switch(Engine(), reinterpret_cast<unsigned char*>(message),
                      Pointer(first), Pointer(second), static_cast<char>(third));
}
void OnlineEmailEntryScreen::HandleMessage(volatile unsigned& message, volatile unsigned& first,
                                      volatile unsigned& second, volatile unsigned& third) {
    const unsigned heldMessage = message;
    void* const heldTarget = Pointer(first);
    menu.HandleMessage(heldMessage, heldTarget, second, third);
    switch (static_cast<Message>(heldMessage)) {
    case Message::RestoreInputFocus: FocusInput(); break;
    case Message::Activate:
    case Message::SubmitInput: ValidateInput(heldTarget); break;
    case Message::CommitInput: CommitInput(); break;
    case Message::ClearInput: ClearInput(); break;
    case Message::RefreshInput:
    case Message::RefreshSelection: menu.RefreshItems(); break;
    case Message::InformationSharing: OpenInformationSharing(message, first, second, third); break;
    default: break;
    }
}
}  // namespace nfs::frontend
