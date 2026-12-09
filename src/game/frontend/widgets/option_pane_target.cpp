#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/option_scroll_screen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
}

void* OptionScrollScreen::SelectPaneTarget() {
    void* const previous = field_1ec;
    switch (field_1a4) {
        case 0u:
            field_1ec = field_1e0;
            break;
        case 1u:
            field_1ec = field_1dc;
            break;
        case 2u:
            field_1ec = field_1e4;
            break;
        case 3u:
            field_1ec = field_1e8;
            break;
        default:
            break;
    }
    return previous;
}

void OptionScrollScreen::DeactivatePreviousPane(void* previous) {
    if (previous != nullptr) {
        void* const entry = static_cast<::nfs::frontend::FEObject*>(previous)->FindScript(reinterpret_cast<const void*>(0x7ab5521au));
        if (entry != nullptr) {
            static_cast<::nfs::frontend::FEObject*>(previous)->MakeScriptCurrent(entry, 0);
            At<unsigned>(entry, 0x10) = 0u;
        }
    }
}

void OptionScrollScreen::ActivateCurrentPane() {
    // Previous-pane callbacks can replace the current target. Hold this new
    // receiver across its lookup/activation, just as the whole operation did.
    void* const current = field_1ec;
    if (current != nullptr) {
        void* const entry = static_cast<::nfs::frontend::FEObject*>(current)->FindScript(reinterpret_cast<const void*>(0x249db7b7u));
        if (entry != nullptr) {
            static_cast<::nfs::frontend::FEObject*>(current)->MakeScriptCurrent(entry, 0);
            At<unsigned>(entry, 0x10) = 0u;
        }
    }
}

void OptionScrollScreen::HandoffCurrentPane() {
    // Activation may replace the target again. The final load deliberately
    // has no null guard; its receiver and payload are read after activation.
    ::nfs::CodeAt<void(void*, void*)>(0x00515e90u)(
        field_10, At<void*>(field_1ec, 0x10));
}

void OptionScrollScreen::RetargetPane() {
    void* const previous = SelectPaneTarget();
    if (previous == field_1ec) {
        return;
    }
    DeactivatePreviousPane(previous);
    ActivateCurrentPane();
    HandoffCurrentPane();
}

// Original522280: ECX screen, no stack arguments, bare RET, void result.
void NFS_THISCALL OptionPaneTargetEntry(void* self) {
    static_cast<OptionScrollScreen*>(self)->RetargetPane();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00522280, nfs::frontend::OptionPaneTargetEntry);
NFS_DIAGNOSTIC_CODE(0x00522280, nfs::frontend::OptionPaneTargetEntry);
