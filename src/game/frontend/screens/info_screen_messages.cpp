#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/info_screen.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/screen_event_post.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned Get8c_515ef0(void* package);
unsigned char NFS_THISCALL NameMatches_516b90(void* manager, const char* name);
void SelectEntryByKey(void* object, const void* key, char alsoClear);
void SelectChildByKey_524920(const char* package, const void* objectKey,
                           const void* scriptKey, char alsoClear);
namespace {
enum class InfoMessage : unsigned {
    CommitPending = 0xc98356ba,
    RequestFallback = 0x911ab364,
    ActivateButton = 0x0c407210,
    RefreshSelection = 0x35f8620b
};
enum class ButtonKey : unsigned { First = 0xb8a7c6cc, Second = 0xb8a7c6cd };
constexpr unsigned kArriveScript = 0x249db7b7;
constexpr unsigned kLeaveScript = 0x7ab5521a;
void* CurrentManager() {
    return *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
}
ButtonKey ButtonOf(void* button) {
    return static_cast<ButtonKey>(*reinterpret_cast<volatile unsigned*>(
        static_cast<unsigned char*>(button) + 0x10));
}
const void* Key(unsigned word) { return reinterpret_cast<const void*>(word); }
}  // namespace

void InfoScreen::DispatchPendingAction(void* pending) {
    auto* const fields = static_cast<volatile InfoScreen*>(this);
    // The manager is held before these two fields; later stages reload it.
    void* const manager = CurrentManager();
    const char* const destination = fields->destinationName;
    const char* const package = fields->base.packageName;
    if (NameMatches_516b90(manager, package) != 0) {
        ScreenPackageStack::Pop(CurrentManager(), 1);
    }
    PostScreenEvent(CurrentManager(), pending, destination, 0xff);
}

void InfoScreen::ChooseButtonAction(void* button) {
    auto* const fields = static_cast<volatile InfoScreen*>(this);
    const ButtonKey buttonKey = ButtonOf(button);
    if (buttonKey == ButtonKey::First) {
        fields->pendingAction = fields->firstAction;
    } else if (buttonKey == ButtonKey::Second) {
        // Native569E70 holds the action before publishing the selection flag.
        void* const action = fields->secondAction;
        fields->secondActionSelected = 1;
        fields->pendingAction = action;
    }
}

void InfoScreen::RefreshButtonSelection(void* const volatile& payload) {
    auto* const fields = static_cast<volatile InfoScreen*>(this);
    const char* const package = fields->base.packageName;
    const unsigned selected = Get8c_515ef0(const_cast<char*>(package));
    // Native569DEF first reads the original payload word after the callback.
    void* const button = payload;
    if (reinterpret_cast<unsigned>(button) != selected) return;
    SelectEntryByKey(button, Key(kArriveScript), 1);
    // The animation callback may change the tag; inspect it only afterward.
    const ButtonKey buttonKey = ButtonOf(button);
    unsigned otherKey;
    if (buttonKey == ButtonKey::First) otherKey = static_cast<unsigned>(ButtonKey::Second);
    else if (buttonKey == ButtonKey::Second) otherKey = static_cast<unsigned>(ButtonKey::First);
    else return;
    SelectChildByKey_524920(fields->base.packageName, Key(otherKey), Key(kLeaveScript), 1);
}

void InfoScreen::RouteMessage(const volatile unsigned& message, void* const volatile& payload) {
    auto* const fields = static_cast<volatile InfoScreen*>(this);
    // Capture the pending action before reading the public message word.
    void* const pending = fields->pendingAction;
    if (pending != nullptr) {
        if (message == static_cast<unsigned>(InfoMessage::CommitPending))
            DispatchPendingAction(pending);
        return;
    }
    const auto kind = static_cast<InfoMessage>(message);
    switch (kind) {
        case InfoMessage::RequestFallback: {
            void* const action = fields->fallbackAction;
            if (action != nullptr) fields->pendingAction = action;
            return;
        }
        case InfoMessage::ActivateButton:
            ChooseButtonAction(payload);
            return;
        case InfoMessage::RefreshSelection:
            RefreshButtonSelection(payload);
            return;
        default:
            return;
    }
}

void InfoScreen::RouteBorrowed(InfoScreen* self, const volatile unsigned& message,
                               void* const volatile& payload) {
    self->RouteMessage(message, payload);
}
void NFS_THISCALL InfoScreen::HandleMessage(InfoScreen*, unsigned, void*, void*, void*) {
    // Only original public S4/S8 addresses cross into the aligned C++ router.
    // Other words are unread; callee-private frames/residues are not mirrored.
    asm volatile(
        "lea 8(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea 8(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $16"
        : : "i"(&InfoScreen::RouteBorrowed) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00569d60, nfs::frontend::InfoScreen::HandleMessage);
NFS_DIAGNOSTIC_CODE(0x00569d60, nfs::frontend::InfoScreen::HandleMessage);
