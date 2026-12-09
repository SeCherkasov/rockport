#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/save/storage_feature_gates.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/save/memory_card_dialog_detail.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/save/memcard_prompt_text.h"
#include "game/frontend/engine/fengine.h"


namespace nfs::str {
unsigned HashUpperUnsigned(const char*);
}

namespace nfs::frontend {
unsigned FindOrFallback(unsigned);
void NFS_THISCALL Announce_519550(void*, unsigned char, unsigned);
void NFS_THISCALL UIMemcardBase_HandleAutoSaveError(void*);
void RecordExit_519730(void*);
template<unsigned State, int Sent> void NFS_THISCALL EnterState(void*, unsigned);

using namespace memory_card_dialog_detail;
namespace {
enum OperationBand : unsigned {
    ConfirmCard = 0x10,
    LeaveIdleScreen = 0x20,
    ClearDialog = 0x30,
    RefreshSelection = 0x40,
    ExplainCard = 0x50,
    RefreshMissingCard = 0x60,
    ConfirmExistingCard = 0x70,
    EnterPendingState = 0x80,
    CompleteAutoSave = 0x90,
    RetryOrLeave = 0xa0,
    AdvanceOperation = 0xb0,
    FinishOperation = 0xd0
};

volatile unsigned& OperationMode() {
    return Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags));
}

unsigned OperationBusy() {
    return Global<unsigned>(NFS_ADDR(::nfs::frontend::StorageGates().storageEnabled));
}

const char* CurrentProfileName() {
    void* const profile = At<void*>(Profile(), 0x10);
    return attrib::UserProfile::Name(reinterpret_cast<const attrib::UserProfile*>(profile));
}
}

unsigned MemoryCardDialogScreen::PublishCardNotices() {
    unsigned mode = OperationMode();
    if ((mode & 0x4000u) != 0) {
        const char* const name = Global<const char*>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().firstWord));
        void* const engine = Engine();
        Emit(engine, 0x5afe12f4u, name, -1, 0xff);
        mode = OperationMode();
    }
    if ((mode & 0x400000u) != 0 ||
        ((mode & 0x10000u) != 0 && (mode & 0xf0u) == AdvanceOperation)) {
        // Native 562C9F..562CC0 holds both values across HashUpperUnsigned.
        const char* const package = Package(this);
        void* const engine = Engine();
        const unsigned message = str::HashUpperUnsigned(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089F1B4)));
        Emit(engine, message, package, -4, 0xff);
        mode = OperationMode();
    }
    return mode;
}

void MemoryCardDialogScreen::CopyCurrentProfileName() {
    const char* const name = CurrentProfileName();
    str::Copy(profileName, name);
}

void MemoryCardDialogScreen::PublishAndRestartAutoSave() {
    const char* const name = CurrentProfileName();
    const char* const format = reinterpret_cast<const char*>(FindOrFallback(0x50d23ebdu));
    void* const panel = View(this)->keyboard.keyboardPanel;
    ::nfs::frontend::FEString::Format(panel, format, name);
    Announce_519550(this, 1, 0);
    reinterpret_cast<MemoryCardDialogScreen*>(this)->ResetChoiceGroups();
    View(this)->dialogVisible = 0;
    CopyCurrentProfileName();
    static_cast<MemoryCard*>(Pending())->StartAutoSave(1);
}

bool MemoryCardDialogScreen::AdvanceCardOperation(unsigned mode, unsigned& busy) {
    unsigned previous = mode & 0xf0u;
    unsigned next;
    if (At<unsigned char>(Profile(), 3) != 0) {
        if (static_cast<MemoryCard*>(Pending())->IsSaveAllowed(0) != 0) {
            PublishAndRestartAutoSave();
            return false;
        }
        const unsigned fresh = OperationMode();
        previous = fresh & 0xf0u;
        next = (fresh & 0xffffff5fu) | ExplainCard;
    } else {
        next = (mode & 0xffffff6fu) | RefreshMissingCard;
    }
    OperationMode() = next;
    // Native 562D2F..562D3B reads busy between these two publications.
    busy = OperationBusy();
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().previousMode)) = previous;
    return true;
}

void MemoryCardDialogScreen::BroadcastCardSelection() {
    void* const registry = Engine();
    const unsigned head = reinterpret_cast<unsigned>(At<void*>(registry, 0)) +
                          offsetof(FEngine, activePackages);
    if (head == 0) {
        return;
    }
    FEPackage* node = At<FEPackage*>(reinterpret_cast<void*>(head),
                                   offsetof(FEPackageList, head));
    while (node != nullptr) {
        FEngine* const engine = At<FEngine*>(registry, 0);
        engine->QueueMessage(reinterpret_cast<void*>(0x5a051729u), nullptr, node,
                             reinterpret_cast<void*>(0xffffffffu), nullptr);
        node = static_cast<volatile FEPackage*>(node)->next;
    }
}

void MemoryCardDialogScreen::AnnounceCardCompletion() {
    const char* const package = Package(this);
    void* const engine = Engine();
    Emit(engine, 0x461a18eeu, package, -1, 0xff);
}

// Native 562C30: thiscall with no incoming words, RET0; no result is consumed.
void MemoryCardDialogScreen::StepCardOperation() {
    unsigned busy = OperationBusy();
    for (;;) {
        if (busy == 0) {
            AnnounceCardCompletion();
            return;
        }
        MemcardPromptText::SetText(
            this, reinterpret_cast<const char*>(NFS_AT(rdata_0089DFA0)));
        void* const panel = View(this)->keyboard.keyboardPanel;
        At<unsigned>(panel, 0x1c) |= 0x80u;
        const unsigned mode = PublishCardNotices();
        switch (mode & 0xf0u) {
        case ConfirmCard:
        case ConfirmExistingCard:
            if (At<unsigned char>(Profile(), 3) != 0 && (mode & 0x20000u) == 0) {
                ShowConfirmation(0x87c7577eu, 0x06000000u);
            } else {
                ClearCardPane();
            }
            return;
        case LeaveIdleScreen:
            if (MemoryCard::IsIdle() && OperationBusy() != 0) {
                ClearCardPane();
            } else {
                RecordExit_519730(reinterpret_cast<void*>(0x8867412du));
            }
            return;
        case ClearDialog:
            reinterpret_cast<MemoryCardDialogScreen*>(this)->ResetChoiceGroups();
            View(this)->dialogVisible = 0;
            ClearCardPane();
            return;
        case RefreshSelection:
        case RefreshMissingCard:
            BroadcastCardSelection();
            return;
        case ExplainCard:
            CopyCurrentProfileName();
            DispatchState(6);
            return;
        case EnterPendingState:
            EnterState<2, -1>(Pending(), 0);
            return;
        case CompleteAutoSave:
            View(this)->closeMailbox = 1;
            UIMemcardBase_HandleAutoSaveError(this);
            return;
        case RetryOrLeave:
            if ((mode & 0x8000u) != 0) {
                static_cast<MemoryCard*>(Pending())->BeginRun(1);
            } else {
                reinterpret_cast<MemoryCardDialogScreen*>(this)->ResetChoiceGroups();
                View(this)->dialogVisible = 0;
                ShowConfirmation(0x750eb45cu, 0x0c000000u);
            }
            return;
        case AdvanceOperation:
            if (AdvanceCardOperation(mode, busy)) {
                continue;
            }
            return;
        case FinishOperation:
            View(this)->closeMailbox = 1;
            FinishCardOperation();
            return;
        default:
            return;
        }
    }
}
}  // namespace nfs::frontend
