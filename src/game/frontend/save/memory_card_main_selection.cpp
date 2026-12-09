#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/input/replay/session.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/save/memory_card_dialog_screen.h"
#include "game/frontend/save/memory_card_main_detail.h"

namespace nfs::frontend {
using namespace memory_card_main_detail;

void MemoryCardMainScreen::AcceptName(const char* text) {
    str::Copy(selectedName, text);
    auto* const list = At<MemcardListScreen*>(this, 0x78);
    const unsigned choice = reinterpret_cast<volatile MemcardListScreen*>(list)->deviceChoice;
    if (choice == 0 || choice == 1) {
        void* const pending = ScreenList();
        At<unsigned>(pending, 0x38) = choice == 0 ? 5u : 6u;
        At<char*>(pending, 0x3c) = selectedName;
    }
    reinterpret_cast<MemoryCardDialogScreen*>(this)->DismissPendingScreen();
}

void MemoryCardMainScreen::OpenOnlyProfile() {
    // 563F14 holds the ring head across the name-length callback.
    const auto* const head = At<MemoryCardMainLink*>(this, 0x7c);
    const unsigned skip = NameLength_518350(ScreenList());
    const unsigned text = reinterpret_cast<unsigned>(head) + skip + 8u;
    str::Copy(selectedName, reinterpret_cast<const char*>(text));
    static_cast<MemoryCard*>(ScreenList())->Load(selectedName);
}

void MemoryCardMainScreen::OpenProfileNameEntry() {
    if (At<unsigned short>(ScreenList(), 0x4a) != 0x0b) {
        reinterpret_cast<MemoryCardDialogScreen*>(this)->DispatchState(2);
        return;
    }
    const char* const package = At<const char*>(this, 0x10);
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(EngineWrapper()), Pointer(kLeave), package, -1, 0xff);
}

void MemoryCardMainScreen::UseCurrentProfile() {
    void* const manager = ProfileManager();
    if (At<unsigned char>(manager, 3) == 0) {
        reinterpret_cast<MemoryCardDialogScreen*>(this)->DispatchState(2);
        return;
    }
    const char* const name = attrib::UserProfile::Name(
        reinterpret_cast<const attrib::UserProfile*>(At<void*>(manager, 0x10)));
    str::Copy(selectedName, name);
    reinterpret_cast<MemoryCardDialogScreen*>(this)->DispatchState(4);
}

void MemoryCardMainScreen::ResetPendingOperation() {
    void* const pending = ScreenList();
    At<unsigned>(pending, 0x38) = 0;
    At<unsigned char>(pending, 0x14) = 0;
    At<unsigned>(pending, 0x40) = 10;
    At<unsigned short>(pending, 0x48) = 0;
    if (::nfs::replay::PlaybackStateWord() == 0) {
        // Keep this pending object, but load its backend after the callback.
        Storage(pending)->SetMonitor(1);
    }
}

void MemoryCardMainScreen::ChooseOperation() {
    void* const pending = ScreenList();
    save::StorageInterface* const storage = Storage(pending);
    At<unsigned char>(pending, 0x1a) = 1;
    storage->UpdateFlags(0, 0xffffffffu);

    const unsigned countBits = stl::RingPositionOf(&pendingGroups, nullptr);
    const int count = __builtin_bit_cast(int, countBits);
    const unsigned mode = Mode();
    switch (mode & 0xf0u) {
        case 0x10:
        case 0x30:
        case 0x70:
            if (count != 0) {
                ResetPendingOperation();
            } else {
                reinterpret_cast<::nfs::frontend::MemoryCardDialogScreen*>(this)->ShowOK(0xba373453u, 0x03000000u);
            }
            return;
        case 0x20:
            At<unsigned char>(Pointer(NFS_ADDR(::nfs::frontend::MainMenuTransition::AcceptedProfile()))) = 1;
            if (count > 1) {
                ResetPendingOperation();
            } else if (count == 1) {
                OpenOnlyProfile();
            } else {
                OpenProfileNameEntry();
            }
            return;
        case 0x40:
            UseCurrentProfile();
            return;
        case 0x60:
            if (At<unsigned char>(ProfileManager(), 3) == 0 ||
                (mode & 0x00080000u) != 0) {
                reinterpret_cast<MemoryCardDialogScreen*>(this)->DispatchState(2);
            } else {
                reinterpret_cast<MemoryCardDialogScreen*>(this)->DispatchState(1);
            }
            return;
        default:
            return;
    }
}
}  // namespace nfs::frontend
