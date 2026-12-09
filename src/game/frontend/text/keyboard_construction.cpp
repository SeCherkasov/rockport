#include "game/time/published_clock_ticks.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/text/keyboard_construction.h"

#include "game/frontend/screens/keyboard_keypad_presentation.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
// Accepted MenuScreen base contract, also declared by track_selection_detail.h.
void* NFS_THISCALL ConstructBaseScreen_586290(void*, void*);
void NFS_THISCALL FEKeyboard_UpdateVisuals(void*);
namespace {
class KeyboardScreenConstruction {
public:
    KeyboardScreenConstruction(FEKeyboard* keyboard, void* setup, KeyboardConstructionFrame& frame)
        : keyboard_(keyboard), setup_(setup), frame_(frame), completed_(false) {}
    void* Run() {
        platform::RunWithRuntimeCleanup(BuildScreen, ReleaseUnfinishedBase, this);
        return keyboard_;
    }
private:
    FEKeyboard* const keyboard_;
    void* const setup_;
    volatile KeyboardConstructionFrame& frame_;
    volatile bool completed_;
    static void BuildScreen(void* payload) {
        auto& work = *static_cast<KeyboardScreenConstruction*>(payload);
        // Native publishes the outgoing setup before repeating selfS-10.
        work.frame_.unwindSelf = work.keyboard_;
        ConstructBaseScreen_586290(work.keyboard_, work.setup_);
        work.keyboard_->PublishInitialKeyboardState(work.setup_,
            const_cast<KeyboardConstructionFrame&>(work.frame_));
        work.keyboard_->InitializeKeyboardPresentation();
        // The accepted cleanup framework calls cleanup on normal return too.
        // Keep native state0 intact on success; only unwind consumes the credit.
        work.completed_ = true;
    }
    static void ReleaseUnfinishedBase(void* payload) {
        auto& work = *static_cast<KeyboardScreenConstruction*>(payload);
        if (!work.completed_ && work.frame_.cleanupState >= 0) {
            work.frame_.cleanupState = -1;
            FEKeyboard* const currentBase = work.frame_.unwindSelf;
            reinterpret_cast<::nfs::frontend::BaseScreen*>(currentBase)->Destroy();
        }
    }
};
}  // namespace

void FEKeyboard::PublishInitialKeyboardState(void* heldSetup, KeyboardConstructionFrame& borrowed) {
    auto& frame = static_cast<volatile KeyboardConstructionFrame&>(borrowed);
    auto* const fields = static_cast<volatile FEKeyboard*>(this);
    fields->field_0 = NFS_AT(rdata_008A2694, 0x1c);
    fields->firstVisibleUnit = 0;
    frame.cleanupState = 0;
    // EDI held the setup pointer before the base call; only setup+4 is late.
    const unsigned layout = *reinterpret_cast<volatile unsigned*>(
        static_cast<unsigned char*>(heldSetup) + 4);
    fields->field_31c = layout;
    const unsigned stamp = *reinterpret_cast<volatile unsigned*>(NFS_AT(publishedWallClockTicks));
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0091D4A8)) = stamp;
}

void FEKeyboard::InitializeKeyboardPresentation() {
    KeyboardKeypadPresentation(this).Initialize();
    FEKeyboard_UpdateVisuals(this);
}

void* FEKeyboard::ConstructBorrowed(void* heldSetup, KeyboardConstructionFrame& frame) {
    return KeyboardScreenConstruction(this, heldSetup, frame).Run();
}
}  // namespace nfs::frontend
