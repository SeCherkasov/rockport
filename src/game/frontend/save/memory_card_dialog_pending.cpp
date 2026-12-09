#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/career/career_settings.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/save/memory_card_dialog_detail.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/database/frontend_database.h"

namespace nfs::sweep48 {
void NFS_THISCALL Publish_559e40(void*, void*);
}

namespace nfs::frontend {
void RecordExit_519730(void*);

using namespace memory_card_dialog_detail;
namespace {
enum PendingAction : unsigned {
    SaveAndStartCareer = 0x01000000,
    CancelOperation = 0x03000000,
    ConfirmRun = 0x04000000,
    SaveCurrentProfile = 0x05000000,
    ClearProfilePane = 0x06000000,
    NotifyProfileChanged = 0x07000000,
    ShowCompletion = 0x08000000,
    CompleteScreenAction = 0x09000000,
    ConfirmRace = 0x0a000000,
    RefreshPackages = 0x0b000000,
    LeaveOrRefresh = 0x0c000000,
    DismissOperation = 0x0d000000
};

volatile unsigned& ModeWord() {
    return Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags));
}

volatile unsigned& PreviousMode() {
    return Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().previousMode));
}

void* CareerRecord() {
    return static_cast<volatile cFrontendDatabase*>(Profile())->userProfile;
}

// Native tests the wrapped engine+0xD8 address, not the engine pointer.
// The wrapper remains held while its engine and each node link are reread.
bool QueueToActivePackages(void* registry, unsigned message) {
    const unsigned head = reinterpret_cast<unsigned>(At<void*>(registry, 0)) +
                          offsetof(FEngine, activePackages);
    if (head == 0) {
        return false;
    }
    FEPackage* node = At<FEPackage*>(reinterpret_cast<void*>(head),
                                   offsetof(FEPackageList, head));
    if (node == nullptr) {
        return false;
    }
    do {
        FEngine* const engine = At<FEngine*>(registry, 0);
        engine->QueueMessage(reinterpret_cast<void*>(message), nullptr, node,
                             reinterpret_cast<void*>(0xffffffffu), nullptr);
        node = static_cast<volatile FEPackage*>(node)->next;
    } while (node != nullptr);
    return true;
}
}

void MemoryCardDialogScreen::AnnouncePendingAction(unsigned message, int target) {
    const char* const package = Package(this);
    void* const engine = Engine();
    Emit(engine, message, package, target, 0xff);
}

void MemoryCardDialogScreen::ConfirmPendingSave(void* profile, bool startCareer) {
    cFrontendDatabase::CreateProfileBackup(static_cast<cFrontendDatabase*>(profile), 1);
    unsigned mode = ModeWord();
    if ((mode & 0x240000u) == 0) {
        cFrontendDatabase::EndSession(static_cast<cFrontendDatabase*>(Profile()));
        if (startCareer) {
            mode = ModeWord();
        }
    }
    if (startCareer) {
        if ((mode & 0x80000u) != 0) {
            void* const record = CareerRecord();
            CareerSettings::StartCareer(reinterpret_cast<CareerSettings*>(static_cast<unsigned char*>(record) + 0xa8), 0);
            mode = ModeWord();
        }
        if ((mode & 0xf0u) == 0x20u) {
            PreviousMode() = 0x20u;
            ModeWord() = (mode & 0xffffff6fu) | 0x60u;
        }
    }
    DispatchState(10);
}

void MemoryCardDialogScreen::BeginPendingRace() {
    At<unsigned char>(Pending(), 0x25) = 1;
    At<unsigned char>(CareerRecord(), 0x38) = 1;
    const unsigned mode = ModeWord();
    PreviousMode() = mode & 0xf0u;
    ModeWord() = (mode & 0xffffffbfu) | 0xb0u;
    StepCardOperation();
}

void MemoryCardDialogScreen::NotifyPendingPackages() {
    void* registry = Engine();
    if (QueueToActivePackages(registry, 0x7e998e5eu)) {
        // Native reloads the wrapper only after completing a nonempty first walk.
        registry = Engine();
    }
    QueueToActivePackages(registry, 0x461a18eeu);
}

void MemoryCardDialogScreen::RestorePendingRecord() {
    reinterpret_cast<MemoryCardDialogScreen*>(this)->ResetChoiceGroups();
    View(this)->dialogVisible = 0;
    void* const record = At<void*>(Pending(), 0x30);
    if (record != nullptr) {
        sweep48::Publish_559e40(this, record);
    }
}

// Native 0x563380: thiscall five words, RET20; no formal is rewritten.
void MemoryCardDialogScreen::HandlePendingAction(void* payload, unsigned char cancelled) {
    const bool confirmed = At<unsigned>(payload, 0x10) == 0xb8a7c6cdu && cancelled == 0;
    const unsigned mode = ModeWord();
    const unsigned action = mode & 0x0f000000u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_20)) = action;
    ModeWord() = mode & 0xf0ffffffu;
    reinterpret_cast<MemoryCardDialogScreen*>(this)->ResetChoiceGroups();

    switch (action) {
    case SaveAndStartCareer:
        if (confirmed) {
            ConfirmPendingSave(Profile(), true);
        } else {
            if ((ModeWord() & 0x80000u) != 0) {
                cFrontendDatabase::RestoreProfileBackup(static_cast<cFrontendDatabase*>(Profile()));
            }
            AnnouncePendingAction(0x8867412du, -1);
        }
        return;
    case CancelOperation:
    case DismissOperation:
        AnnouncePendingAction(0x8867412du, -1);
        return;
    case ConfirmRun:
        if (confirmed) {
            DispatchState(12);
        } else {
            if ((ModeWord() & 0xf0u) == 0x60u) {
                At<unsigned char>(CareerRecord(), 0x38) = 0;
            }
            AnnouncePendingAction(0xdc12af2eu, -1);
        }
        return;
    case SaveCurrentProfile: {
        void* const profile = Profile();
        if (confirmed) {
            ConfirmPendingSave(profile, false);
        } else {
            cFrontendDatabase::RestoreProfileBackup(static_cast<cFrontendDatabase*>(profile));
            RecordExit_519730(reinterpret_cast<void*>(0x8867412du));
        }
        return;
    }
    case ClearProfilePane:
        if (confirmed) {
            ClearCardPane();
        } else {
            AnnouncePendingAction(0x8867412du, -1);
        }
        return;
    case NotifyProfileChanged:
        AnnouncePendingAction(0x461a18eeu, -1);
        return;
    case ShowCompletion:
        DispatchState(11);
        return;
    case CompleteScreenAction:
        AnnouncePendingAction(0x40e73793u, -4);
        DispatchState(3);
        return;
    case ConfirmRace:
        if (confirmed) {
            BeginPendingRace();
        } else {
            At<unsigned char>(CareerRecord(), 0x38) = 0;
            AnnouncePendingAction(0x8867412du, -1);
        }
        return;
    case RefreshPackages: {
        const unsigned current = ModeWord();
        if ((current & 0xf0u) == 0xa0u && (current & 0x8000u) == 0) {
            ModeWord() = (current & 0xfffffff1u) | 1u;
        }
        NotifyPendingPackages();
        return;
    }
    case LeaveOrRefresh:
        if (confirmed) {
            static_cast<MemoryCard*>(Pending())->BeginRun(1);
        } else {
            At<unsigned char>(CareerRecord(), 0x38) = 0;
            NotifyPendingPackages();
        }
        return;
    default:
        RestorePendingRecord();
        return;
    }
}
}  // namespace nfs::frontend
