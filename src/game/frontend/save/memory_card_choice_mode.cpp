#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/save/memory_card_dialog_detail.h"
#include "game/frontend/save/memory_card_choice_keys.h"

namespace nfs::frontend {
using namespace memory_card_dialog_detail;

__attribute__((noipa))
void MemoryCardDialogScreen::SetChoiceLines(void* first, void* second, void* third) {
    // These references retain the public method's physical incoming words.
    asm volatile("" : "+m"(first), "+m"(second), "+m"(third) :: "memory");
    SetChoiceLinesBorrowed(first, second, third);
}

void MemoryCardDialogScreen::SetChoiceLinesBorrowed(
    void* const volatile& first, void* const volatile& second,
    void* const volatile& third) {
    unsigned selection = 0;
    void* const heldThird = third;
    if (heldThird != nullptr) {
        void* const heldFirst = first;
        View(this)->buttonMode = 3;
        ApplyChoiceGroup(0, 1, heldFirst);
        void* const lateSecond = second;
        ApplyChoiceGroup(1, 1, lateSecond);
        ApplyChoiceGroup(2, 1, heldThird);
    } else {
        void* const heldSecond = second;
        if (heldSecond != nullptr) {
            void* const heldFirst = first;
            View(this)->buttonMode = 2;
            ApplyChoiceGroup(0, 1, heldFirst);
            ApplyChoiceGroup(1, 1, heldSecond);
            ApplyChoiceGroup(2, 0, nullptr);
        } else {
            void* const heldFirst = first;
            if (heldFirst != nullptr) {
                View(this)->buttonMode = 1;
                ApplyChoiceGroup(0, 0, nullptr);
                ApplyChoiceGroup(1, 1, heldFirst);
                ApplyChoiceGroup(2, 0, nullptr);
                selection = 1;
            }
        }
    }
    PublishChoiceSelection(selection);
}

void MemoryCardDialogScreen::PublishChoiceSelection(unsigned selection) {
    const unsigned key = ChoiceKey(selection, false);
    const char* const package = Package(this);
    SelectAttachedByKey_515e90(package, reinterpret_cast<const void*>(key));
    View(this)->dialogVisible = 1;
    const unsigned flags = Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags));
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_20)) = flags & 0x0f000000u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) = flags & 0xf0ffffffu;
}

__attribute__((noipa))
void MemoryCardDialogScreen::ApplyDialogMode(void* text, unsigned mode,
                                             void* first, void* second,
                                             void* third) {
    asm volatile("" : "+m"(text), "+m"(mode), "+m"(first),
                 "+m"(second), "+m"(third) :: "memory");
    ApplyDialogModeBorrowed(text, mode, first, second, third);
}

void MemoryCardDialogScreen::ApplyDialogModeBorrowed(
    void* const volatile& text, const volatile unsigned& mode,
    void* const volatile& first, void* const volatile& second,
    void* const volatile& third) {
    DismissPendingScreen();
    ResetChoiceGroups();
    void* const currentText = text;
    SetDialogText(currentText);
    const unsigned currentMode = mode;
    switch (currentMode) {
        case 1: {
            void* const heldFirst = first;
            unsigned selection = 0;
            if (heldFirst != nullptr) {
                View(this)->buttonMode = 1;
                ApplyChoiceGroup(0, 0, nullptr);
                ApplyChoiceGroup(1, 1, heldFirst);
                ApplyChoiceGroup(2, 0, nullptr);
                selection = 1;
            }
            PublishChoiceSelection(selection);
            break;
        }
        case 2: {
            void* const heldSecond = second;
            void* const heldFirst = first;
            SetChoiceLines(heldFirst, heldSecond, nullptr);
            break;
        }
        case 3: {
            void* const heldThird = third;
            void* const heldSecond = second;
            void* const heldFirst = first;
            SetChoiceLines(heldFirst, heldSecond, heldThird);
            break;
        }
        default:
            At<unsigned char>(Pending(), 0x14) = 0;
            break;
    }
    AnnounceDialogMode();
}

void MemoryCardDialogScreen::AnnounceDialogMode() {
    if (View(this)->dialogPublished == 1) {
        return;
    }
    const char* const package = Package(this);
    View(this)->dialogPublished = 1;
    void* const wrapper = Engine();
    Emit(wrapper, 0xc0f2ae7cu, package, -4, 0xff);

    const char* const initializedPackage = Package(this);
    void* const initializedWrapper = Engine();
    const unsigned key = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B854)));
    Emit(initializedWrapper, key, initializedPackage, -4, 0xff);
    const unsigned char published = View(this)->dialogPublished;
    At<unsigned char>(Pending(), 0x26) = published;
}
}  // namespace nfs::frontend
