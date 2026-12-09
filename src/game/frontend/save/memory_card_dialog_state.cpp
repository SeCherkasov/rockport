#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/save/memory_card_dialog_detail.h"

#include "game/attrib/profiles/user_profile.h"

namespace nfs::frontend {

using namespace memory_card_dialog_detail;
namespace {
enum CardState : unsigned {
    ConfirmOperation = 1,
    ExplainOperation = 2,
    InvokeScreenAction = 3,
    ConfirmDelete = 4,
    ExplainCardError = 6,
    SaveProfileName = 8,
    ShowOperationResult = 9,
    ShowSaveFailure = 10,
    ShowCompletion = 11,
    StartPendingRun = 12
};
}

void MemoryCardDialogScreen::ResolveCardState(unsigned requestedState) {
    if (requestedState != 0) {
        View(this)->cardState = requestedState;
    } else {
        auto* const profile = At<attrib::UserProfile*>(Profile(), 0x10);
        if (attrib::UserProfile::IsProfileNamed(profile) == 0) {
            View(this)->cardState = ExplainOperation;
        }
    }
}

void MemoryCardDialogScreen::ShowOperationPrompt() {
    const unsigned flags = Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags));
    unsigned message;
    if ((flags & 0x80000u) != 0) {
        message = 0xbadd522cu;
    } else if ((flags & 0x10000u) != 0) {
        message = 0x93c25b3du;
    } else {
        message = 0xbe97590fu + ((flags & 0x8000u) != 0 ? 0x39ad3047u : 0u);
    }
    ShowConfirmation(message, 0x01000000u);
}

void MemoryCardDialogScreen::InvokeStateAction() {
    using Action = void NFS_THISCALL(void*);
    const unsigned table = View(this)->keyboard.base.table;
    Action* const action = At<Action*>(reinterpret_cast<void*>(table), 0x14);
    action(this);
}

void MemoryCardDialogScreen::SaveNamedProfile() {
    void* const profile = At<void*>(Profile(), 0x10);
    char* const name = profileName;
    Name_56da30(profile, name, 1);
    void* const pending = Pending();
    static_cast<MemoryCard*>(pending)->Save(name);
}

void MemoryCardDialogScreen::AnnounceSaveFailure() {
    const char* const package = Package(this);
    void* const engine = Engine();
    Emit(engine, 0x001c8aceu, package, -4, 0xff);
    ShowOK(0xb01be5ddu, 0x08000000u);
}

void MemoryCardDialogScreen::DispatchState(unsigned requestedState) {
    DispatchStateBorrowed(requestedState);
}

// Native 0x544370 reads the request before resolving the current state.
// Its state-12 arm at 0x54445B overwrites the original incoming word.
void MemoryCardDialogScreen::DispatchStateBorrowed(volatile unsigned& requestedState) {
    const unsigned requested = requestedState;
    ResolveCardState(requested);
    switch (View(this)->cardState) {
    case ConfirmOperation:
        ShowConfirmation(0x7209349fu, 0x05000000u);
        return;
    case ExplainOperation:
        ShowOperationPrompt();
        return;
    case InvokeScreenAction:
        InvokeStateAction();
        return;
    case ConfirmDelete:
        AskDelete();
        return;
    case ExplainCardError:
        AskCardError();
        return;
    case SaveProfileName:
        SaveNamedProfile();
        return;
    case ShowOperationResult:
        ShowOK(0xd9783c57u, 0x03000000u);
        return;
    case ShowSaveFailure:
        AnnounceSaveFailure();
        return;
    case ShowCompletion:
        ShowOK(0xb380362fu, 0x09000000u);
        return;
    case StartPendingRun: {
        requestedState = 0;
        void* const pending = Pending();
        static_cast<MemoryCard*>(pending)->BeginRun(0);
        return;
    }
    default:
        return;
    }
}
}  // namespace nfs::frontend
