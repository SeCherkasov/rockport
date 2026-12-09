#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/save/storage_feature_gates.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/save/memory_card_dialog_screen.h"
#include "game/frontend/save/memory_card_boot_detail.h"

namespace nfs::frontend {
using namespace memory_card_boot_detail;

void MemoryCardBootScreen::EnterStorageFlow() {
    void* const screens = ScreenList();
    At<unsigned char>(screens, 0x18) = 1;
    At<unsigned>(Pointer(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags))) = 0x20;
    Storage(screens)->UpdateFlags(1, 0x4000);
}
void MemoryCardBootScreen::ReturnToPreviousScreen() {
    BootFlowManager::StepBack(BootFlowManager::Current(), 0xff);
    At<unsigned char>(ScreenList(), 0x26) = 0;
}
void MemoryCardBootScreen::PublishInitialization() {
    // Hold each package before its associated engine lookup/callback.
    const char* const package = At<const char*>(this, 0x10);
    At<unsigned char>(this, 0x74) = 1;
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(Engine()), Pointer(kShowInitialized), package, -4, 0xff);

    const char* const nextPackage = At<const char*>(this, 0x10);
    void* const engine = Engine();
    const unsigned message = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B854)));
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(engine), Pointer(message), nextPackage, -4, 0xff);

    const unsigned char published = At<unsigned char>(this, 0x74);
    At<unsigned char>(ScreenList(), 0x26) = published;
}
void MemoryCardBootScreen::ResetStorageFlow() {
    reinterpret_cast<MemoryCardDialogScreen*>(this)->ResetChoiceGroups();
    void* const screens = ScreenList();
    At<unsigned char>(screens, 0x1a) = 1;
    Storage(screens)->UpdateFlags(0, 0xffffffffu);

    if (At<unsigned>(Pointer(NFS_ADDR(::nfs::frontend::StorageGates().storageEnabled))) == 0) {
        const char* const package = At<const char*>(this, 0x10);
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(Engine()), Pointer(kEnterStorage), package, -1, 0xff);
        return;
    }
    static_cast<MemoryCard*>(ScreenList())->PrepareStorageRequest();
    if (At<unsigned char>(this, 0x74) != 1) {
        PublishInitialization();
    }
    At<unsigned char>(this, 0x74) = 1;
}
void MemoryCardBootScreen::Notify(unsigned message, void* second,
                                 unsigned third, unsigned fourth) {
    // The native EDI message survives the base callback; other arguments
    // are used only by that callback.
    unsigned heldMessage = message;
    asm volatile("" : "+r"(heldMessage) : : "memory");
    reinterpret_cast<::nfs::frontend::MemoryCardDialogScreen*>(this)->Notify(heldMessage, second, third, fourth);
    switch (heldMessage) {
    case kResetStorage:
        ResetStorageFlow();
        break;
    case kEnterStorage:
        EnterStorageFlow();
        ReturnToPreviousScreen();
        break;
    case kLeaveStorage:
        ReturnToPreviousScreen();
        break;
    default:
        break;
    }
}
}  // namespace nfs::frontend
