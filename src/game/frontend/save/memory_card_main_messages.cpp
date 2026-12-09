#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/save/memory_card_dialog_screen.h"
#include "game/frontend/save/memory_card_main_detail.h"
#include "game/attrib/profiles/user_profile.h"

namespace nfs::frontend {
using namespace memory_card_main_detail;

void MemoryCardMainScreen::CompleteOperation(unsigned message, unsigned heldMode) {
    void* const manager = ProfileManager();
    if ((At<unsigned>(manager, 0x12c) & 0x100u) != 0 &&
        At<unsigned char>(manager, 3) != 0 &&
        At<unsigned char>(At<void*>(manager, 0x10), 0x38) != 0 &&
        (heldMode & 0xf0u) != 0x10u && message != kFinish) {
        static_cast<MemoryCard*>(ScreenList())->BeginRun(1);
    } else if ((heldMode & 0xf0u) == 0x60u && message == kFinish) {
        At<unsigned char>(At<void*>(manager, 0x10), 0x38) = 0;
        reinterpret_cast<::nfs::frontend::MemoryCardDialogScreen*>(this)->ShowOK(0xb04da4adu, 0x07000000u);
    } else {
        RecordExit_519730(Pointer(message));
    }

    void* const pending = ScreenList();
    if (At<unsigned char>(pending, 0x20) != 0 ||
        At<unsigned char>(pending, 0x1e) != 0) {
        static_cast<MemoryCard*>(pending)->FinishSaveSession();
    }
    shape21::HeapFreeFieldThenClear<0x128>(ProfileManager());
}

void MemoryCardMainScreen::HandleLeave(unsigned message) {
    reinterpret_cast<MemoryCardDialogScreen*>(this)->DismissPendingScreen();
    unsigned mode = Mode();
    if ((mode & 0x800u) != 0) {
        auto* const profile = At<attrib::UserProfile*>(ProfileManager(), 0x10);
        if (attrib::UserProfile::IsProfileNamed(profile) != 0) {
            const char* const package = At<const char*>(this, 0x10);
            ScreenEventQueue::QueueForName(
                reinterpret_cast<const ScreenPackageStack*>(EngineWrapper()), Pointer(kEnter), package, -1,
                0xff);
            return;
        }
        // Native 56478E refreshes mode only after the getter path.
        mode = Mode();
    }
    CompleteOperation(message, mode);
}

void MemoryCardMainScreen::BroadcastEnter() {
    void* const wrapper = EngineWrapper();
    const unsigned head = reinterpret_cast<unsigned>(At<void*>(wrapper)) + 0xd8u;
    if (head == 0) {
        return;
    }
    void* entry = At<void*>(Pointer(head), 8);
    while (entry != nullptr) {
        // The wrapper stays held; its engine and the next link are fresh
        // respectively before and after each callback.
        auto* const engine = At<FEngine*>(wrapper);
        engine->QueueMessage(Pointer(kEnter), nullptr, entry,
                             Pointer(0xffffffffu), nullptr);
        entry = At<void*>(entry, 4);
    }
}

void MemoryCardMainScreen::Notify(unsigned message, void* second,
                                   unsigned third, unsigned fourth) {
    // 564639 retains the original message across the inherited handler.
    asm volatile("" : "+r"(message) : : "memory");
    reinterpret_cast<::nfs::frontend::MemoryCardDialogScreen*>(this)->Notify(message, second, third, fourth);
    switch (message) {
        case kEnter:
            shape21::HeapFreeFieldThenClear<0x128>(ProfileManager());
            RecordExit_519730(Pointer(message));
            return;
        case kCancel:
            reinterpret_cast<MemoryCardDialogScreen*>(this)->DismissPendingScreen();
            return;
        case kChoose:
            ChooseOperation();
            return;
        case kLeave:
        case kFinish:
            HandleLeave(message);
            return;
        case kBroadcastEnter:
            BroadcastEnter();
            return;
        case kChooseDevice:
            reinterpret_cast<MemoryCardDialogScreen*>(this)->DispatchState(8);
            return;
        case kShowPrompt:
            reinterpret_cast<::nfs::frontend::MemoryCardDialogScreen*>(this)->ShowOK(0x9e85bba8u, 0x0b000000u);
            return;
        case kChooseProfile:
            reinterpret_cast<MemoryCardDialogScreen*>(this)->DispatchState(4);
            return;
        default:
            return;
    }
}
}  // namespace nfs::frontend
