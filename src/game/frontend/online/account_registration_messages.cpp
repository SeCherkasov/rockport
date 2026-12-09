#include "game/frontend/input/frontend_reference_height.h"
#include "game/frontend/online/account_registration_detail.h"
#include "game/input/bindings/cursor_state.h"
#include "game/frontend/widescreen.h"

namespace nfs::frontend {
using namespace account_registration_detail;
namespace {
constexpr unsigned kAcceptInput = 0x3bf5b345u;
constexpr unsigned kAlternateAccept = 0xda52af6bu;
constexpr unsigned kSelectedAction = 0x0c407210u;
constexpr unsigned kRegistrationAction = 0xd79b07a0u;
constexpr unsigned kRememberInput = 0x81017864u;
constexpr unsigned kCancel = 0x911ab364u;
constexpr unsigned kContinue = 0xe1fde1d1u;
constexpr unsigned kPointerChanged = 0xc9d30688u;
constexpr unsigned kInputChanged = 0xda5b8712u;
using NotifyInput = void NFS_THISCALL(void*, void*, unsigned);
using CloseInput = void NFS_THISCALL(void*);
}

void account_registration_detail::BroadcastChanged(EngineOwner* heldOwner) {
    const unsigned head = reinterpret_cast<unsigned>(At<FEngine*>(heldOwner)) + 0xd8u;
    if (head == 0) {
        return;
    }
    void* entry = At<void*>(Pointer(head), 8);
    while (entry != nullptr) {
        FEngine* const engine = At<FEngine*>(heldOwner);
        engine->QueueMessage(Pointer(0x587c018bu), nullptr, entry, Pointer(0xfffffffcu), nullptr);
        entry = At<void*>(entry, 4);
    }
}

void OnlineAccountRegistrationScreen::NotifySelectedInput() {
    auto* const live = static_cast<volatile OnlineAccountRegistrationScreen*>(this);
    void* const input = live->menu.selectedItem;
    void* const package = live->menu.package;
    void* const table = At<void*>(input);
    auto* const notify = At<NotifyInput*>(table, 4);
    notify(input, package, kInputChanged);
    menu.RefreshItems();
}

void OnlineAccountRegistrationScreen::ConfirmRegistration(void* payload) {
    if (At<unsigned>(payload, 0x10) != kRegistrationAction) {
        return;
    }
    void* const package = static_cast<volatile OnlineAccountRegistrationScreen*>(this)->menu.package;
    if (NameMatches_516b90(Engine(), static_cast<const char*>(package)) == 0) {
        return;
    }
    volatile unsigned record = reinterpret_cast<unsigned>(Fields());
    if (!ValidateEnteredFields(&record)) {
        return;
    }
    ShowTerms_796520();
    EngineOwner* const heldOwner = Engine();
    At<unsigned char>(Pointer(NFS_AT(bss_0091CA6E))) = 0;
    BroadcastChanged(heldOwner);
}

void OnlineAccountRegistrationScreen::RememberSelectedText() {
    auto* const live = static_cast<volatile OnlineAccountRegistrationScreen*>(this);
    const unsigned userIndex = live->userNameRow;
    void* const heldInput = live->menu.selectedItem;
    if (ItemAt_588280(&menu, userIndex) == heldInput) {
        const char* const source = Fields()->userName;
        char* const target = static_cast<char*>(World()) + 0x32c;
        str::Copy(target, source);
        return;
    }
    const unsigned emailIndex = live->emailRow;
    if (ItemAt_588280(&menu, emailIndex) == heldInput) {
        const char* const source = Fields()->email;
        char* const target = static_cast<char*>(World()) + 0x32c;
        str::Copy(target, source);
    }
}

void OnlineAccountRegistrationScreen::SettleTransition() {
    const unsigned message = static_cast<volatile OnlineAccountRegistrationScreen*>(this)->menu.pendingMessage;
    void* const settings = Settings();
    if (message == kCancel) {
        ChangeToPrevScreen_5335d0(settings);
    } else {
        ChangeToNextScreen_533560(settings);
    }
}

void OnlineAccountRegistrationScreen::ApplyPointerSelection(volatile unsigned* arguments) {
    menu.RefreshItems();
    auto* const live = static_cast<volatile OnlineAccountRegistrationScreen*>(this);
    const long double mouseX = input::CursorState::Global().x;
    void* found = live->menu.package;
    volatile float roundedX = static_cast<float>(mouseX - widescreen::HudHalfWidth());
    arguments[1] = __builtin_bit_cast(unsigned, static_cast<float>(roundedX));
    const long double mouseY = input::CursorState::Global().y;
    volatile float roundedY = static_cast<float>(mouseY - At<float>(Pointer(NFS_ADDR(::nfs::frontend::FrontendReferenceHalfHeight()))));
    arguments[3] = __builtin_bit_cast(unsigned, static_cast<float>(roundedY));
    if (found != nullptr) {
        found = LookupName(Engine(), static_cast<const char*>(found));
        if (found != nullptr) {
            found = FindByMatcher(found, Pointer(0x78b4e2a9u));
        }
    }
    // The output buffers are original message and third-argument cells. On a
    // null element the provider leaves their original bit patterns untouched.
    float* const centreX = reinterpret_cast<float*>(const_cast<unsigned*>(arguments));
    float* const centreY = reinterpret_cast<float*>(const_cast<unsigned*>(arguments + 2));
    ElementCentre_524ee0(found, centreX, centreY);
    const long double down = __builtin_bit_cast(float, arguments[3]);
    void* const focus = live->menu.outsideFocus;
    volatile float relativeY = static_cast<float>(down -
        static_cast<long double>(__builtin_bit_cast(float, arguments[2])));
    const long double across = __builtin_bit_cast(float, arguments[1]);
    volatile float relativeX = static_cast<float>(across -
        static_cast<long double>(__builtin_bit_cast(float, arguments[0])));
    if (!PointInBounds_54e760(relativeX, relativeY, focus) || live->menu.inputEnabled == 0) {
        return;
    }
    void* const input = live->menu.selectedItem;
    if (input != nullptr) {
        void* const table = At<void*>(input);
        auto* const close = At<CloseInput*>(table, 0x28);
        close(input);
        live->menu.selectedItem = nullptr;
    }
    void* const freshFocus = live->menu.outsideFocus;
    const unsigned key = At<unsigned>(freshFocus, 0x10);
    void* const package = live->menu.package;
    SelectAttachedByKey_515e90(static_cast<const char*>(package), Pointer(key));
}

void OnlineAccountRegistrationScreen::HandleMessage(volatile unsigned* arguments) {
    const unsigned message = arguments[0];
    const unsigned payload = arguments[1];
    const unsigned third = arguments[2];
    const unsigned fourth = arguments[3];
    menu.HandleMessage(message, Pointer(payload), third, fourth);
    switch (message) {
        case kAcceptInput:
        case kAlternateAccept:
            NotifySelectedInput();
            return;
        case kSelectedAction:
            ConfirmRegistration(Pointer(payload));
            return;
        case kRememberInput:
            RememberSelectedText();
            return;
        case kCancel:
            if (static_cast<volatile OnlineAccountRegistrationScreen*>(this)->menu.inputEnabled != 0) {
                BroadcastChanged(Engine());
            }
            SettleTransition();
            return;
        case kContinue:
            SettleTransition();
            return;
        case kPointerChanged:
        case kInputChanged:
            ApplyPointerSelection(arguments);
            return;
        default:
            return;
    }
}
}  // namespace nfs::frontend
