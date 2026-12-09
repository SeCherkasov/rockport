#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/online/ea_login_detail.h"

namespace nfs::frontend {
using namespace ea_login_detail;
namespace {
enum class LoginMessage : unsigned {
    SelectionChanged = 0x0c407210u,
    ConfirmExit = 0x2c0e485au,
    CancelExit = 0x34dc1bcfu,
    AcceptSelection = 0x406415e3u,
    PreviousChoice = 0x72619778u,
    AskToExit = 0x911ab364u,
    NextChoice = 0x911c0a4bu,
    MouseInput = 0xc98356bau,
    TransitionComplete = 0xe1fde1d1u
};
}
void OnlineEALoginScreen::CloseConfirmation() {
    void* const dialog = View(this)->confirmationDialog;
    if (dialog != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(dialog);
        View(this)->confirmationDialog = nullptr;
    }
}
void OnlineEALoginScreen::ConfirmExit() {
    const char* const heldPackage = Package(this);
    const unsigned text = FindOrFallback(0xafff7c7au);
    const unsigned dialog = static_cast<unsigned>(ShowTwoButtons_598d90(
        reinterpret_cast<unsigned>(heldPackage), reinterpret_cast<unsigned>(Empty()), 1,
        0x70e01038u, 0x417b25e4u, static_cast<unsigned>(LoginMessage::ConfirmExit),
        static_cast<unsigned>(LoginMessage::CancelExit), 1, reinterpret_cast<const char*>(text)));
    View(this)->confirmationDialog = reinterpret_cast<void*>(dialog);
}
void OnlineEALoginScreen::PublishSelection() {
    auto* const state = static_cast<volatile LoginFlowState*>(LoginState());
    if (state != nullptr) {
        auto* const selected = static_cast<volatile ChoiceDatum*>(View(this)->choices.selectedDatum);
        state->selectedAction = selected->action;
    }
}
void OnlineEALoginScreen::PostSelection() {
    const char* const package = Package(this);
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(Engine()), 0x587c018bu, package, -4, 0xff);
}
void OnlineEALoginScreen::CompleteSelection() {
    if (View(this)->exitConfirmed != 0) GoToMainMenu_533460(Package(this));
    else ChangeToNextScreen_533560(LoginState());
}
void OnlineEALoginScreen::HandleMessage(unsigned message, unsigned, unsigned, unsigned) {
    switch (static_cast<LoginMessage>(message)) {
    case LoginMessage::SelectionChanged:
    case LoginMessage::AcceptSelection:
        PublishSelection();
        PostSelection();
        return;
    case LoginMessage::ConfirmExit:
        CloseConfirmation();
        View(this)->exitConfirmed = 1;
        PostSelection();
        return;
    case LoginMessage::CancelExit:
        CloseConfirmation();
        return;
    case LoginMessage::AskToExit:
        ConfirmExit();
        return;
    case LoginMessage::PreviousChoice:
        choices.Previous();
        return;
    case LoginMessage::NextChoice:
        choices.Next();
        return;
    case LoginMessage::MouseInput:
        StepListPointer_5a5540(&choices);
        return;
    case LoginMessage::TransitionComplete:
        CompleteSelection();
        return;
    }
}
} // namespace nfs::frontend
