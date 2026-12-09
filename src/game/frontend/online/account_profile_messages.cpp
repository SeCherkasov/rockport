#include "game/frontend/input/frontend_reference_height.h"
#include "game/frontend/online/account_profile_detail.h"
#include "game/input/bindings/cursor_state.h"
#include "game/frontend/widescreen.h"

namespace nfs::frontend {
using namespace account_profile_detail;
namespace {
constexpr unsigned kSelectedAction = 0x0c407210u;
constexpr unsigned kAcceptAction = 0xd79b07a0u;
constexpr unsigned kRememberName = 0x81017864u;
constexpr unsigned kCancel = 0x911ab364u;
constexpr unsigned kAcceptedName = 0xf6734ad3u;
constexpr unsigned kContinue = 0xe1fde1d1u;
constexpr unsigned kPointerChanged = 0xc9d30688u;
constexpr unsigned kInputChanged = 0xda5b8712u;
using CloseInput = void NFS_THISCALL(void*);
}

void OnlineAccountProfileScreen::RefreshAccountScreens() {
    EngineOwner* const heldOwner = Engine();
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
void OnlineAccountProfileScreen::RememberName() {
    void* const input = static_cast<volatile OnlineAccountProfileScreen*>(this)->nameInput;
    void* const world = World();
    str::Copy(static_cast<char*>(world) + 0x32c, InputText(input));
}
void OnlineAccountProfileScreen::AskToAccept(void* action) {
    if (At<unsigned>(action, 0x10) != kAcceptAction) {
        return;
    }
    void* const package = static_cast<volatile OnlineAccountProfileScreen*>(this)->menu.package;
    const char* const prompt = reinterpret_cast<const char*>(FindOrFallback(0x82ec12c8u));
    ShowTwoButtons_598d90(reinterpret_cast<unsigned>(package), NFS_AT(sharedZeroSentinel),
        1, 0x70e01038u, 0x417b25e4u, kAcceptedName, 0xb4623f67u, 1, prompt);
}
void OnlineAccountProfileScreen::AcceptName() {
    auto* const live = static_cast<volatile OnlineAccountProfileScreen*>(this);
    const char* const heldName = InputText(live->nameInput);
    live->accepted = 1;
    void* const settings = static_cast<unsigned char*>(World()) + 0x134;
    CopyUpper_56e4a0(settings, heldName);
    RefreshAccountScreens();
}
void OnlineAccountProfileScreen::FinishSelection() {
    const unsigned char acceptedName = static_cast<volatile OnlineAccountProfileScreen*>(this)->accepted;
    void* const settings = At<void*>(Pointer(NFS_AT(bss_0091CA68)));
    if (acceptedName != 0) {
        ChangeToNextScreen_533560(settings);
    } else {
        ChangeToPrevScreen_5335d0(settings);
    }
}

void OnlineAccountProfileScreen::ApplyPointerSelection(volatile unsigned* arguments) {
    menu.RefreshItems();
    auto* const live = static_cast<volatile OnlineAccountProfileScreen*>(this);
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

void OnlineAccountProfileScreen::HandleMessage(volatile unsigned* arguments) {
    const unsigned message = arguments[0];
    const unsigned payload = arguments[1];
    const unsigned third = arguments[2];
    const unsigned fourth = arguments[3];
    menu.HandleMessage(message, Pointer(payload), third, fourth);
    switch (message) {
        case kCancel:
            static_cast<volatile OnlineAccountProfileScreen*>(this)->accepted = 0;
            RefreshAccountScreens();
            return;
        case kRememberName:
            RememberName();
            return;
        case kSelectedAction:
            AskToAccept(Pointer(payload));
            return;
        case kAcceptedName:
            AcceptName();
            return;
        case kContinue:
            FinishSelection();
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
