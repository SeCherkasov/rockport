#include "game/runtime/flow/manager.h"
#include "game/input/controller.h"
#include "core/original_data/shared/objects.h"
#include "game/frontend/original_data/objects.h"
#include "game/frontend/input/input_event_table.h"
#include "core/config.h"
#include "core/original.h"
#include "game/input/bindings/cursor_state.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace nfs::input::controller {
namespace {
bool lastPad = false;
bool mousePointerEnabled = true;
bool buttons[10]{};
bool quitHeld = false;
bool quitPending = false;

void Deadzone(int& axis, unsigned percent, bool signedAxes, unsigned divisor = 100) {
    // DIJOYSTATE uses [0, 65535]. Preserve the slope outside the neutral zone.
    const double center = signedAxes ? 0.0 : 32767.5;
    const double radius = signedAxes ? 10000.0 : 32767.5;
    if (std::abs(static_cast<double>(axis) - center) <= radius * percent / divisor)
        axis = signedAxes ? 0 : 32767;
}
}  // namespace

bool LastInputWasPad() { return lastPad; }
bool MousePointerEnabled() { return mousePointerEnabled; }

void NoteGamepadActivity() {
    lastPad = true;
    if (mousePointerEnabled) {
        mousePointerEnabled = false;
        CursorState::Global().ClearInput();
    }
}

bool ConsumeQuitRequest() {
    const bool pending = quitPending;
    quitPending = false;
    return pending;
}

void ProcessDeviceState(unsigned size, void* state, bool success, bool signedAxes) {
    if (size == 0x110) {
        if (!success) {
            if (signedAxes) return;
            std::memset(buttons, 0, sizeof(buttons));
            quitHeld = quitPending = false;
            return;
        }
        auto* axes = static_cast<int*>(state);
        Deadzone(axes[0], LeftStickDeadzone(), signedAxes);
        Deadzone(axes[1], LeftStickDeadzone(), signedAxes);
        Deadzone(axes[3], RightStickDeadzone(), signedAxes, 200);
        Deadzone(axes[4], RightStickDeadzone(), signedAxes, 200);
        // The signed-range reader is for gameplay axes, not front-end actions.
        if (signedAxes) return;
        const auto* rawButtons = static_cast<unsigned char*>(state) + 48;
        for (unsigned i = 0; i < 10; ++i) {
            buttons[i] = (rawButtons[i] & 0x80) != 0;
        }
        // Front-end defaults: accept A, cancel B, action 1 Y (0x00628A51).
        *reinterpret_cast<unsigned*>(NFS_AT(bss_0091F430, 0x68c)) = 0;
        *reinterpret_cast<unsigned*>(NFS_AT(bss_0091F430, 0x6c0)) = 1;
        *reinterpret_cast<unsigned*>(NFS_AT(bss_0091F430, 0x860)) = 3;
        const bool quit = buttons[8] && buttons[9];
        if (quit && !quitHeld && *reinterpret_cast<unsigned*>(NFS_AT(publishedGameFlow, 0x20)) == 3)
            quitPending = true;
        quitHeld = quit;
    } else if (success && size == 0x100) {
        auto* keys = static_cast<unsigned char*>(state);
        for (unsigned i = 0; i < size; ++i) if (keys[i] & 0x80) { lastPad = false; break; }
    } else if (success && size == 0x14) {
        const auto* mouse = static_cast<const int*>(state);
        const auto* mouseButtons = static_cast<const unsigned char*>(state) + 12;
        const bool moved = mouse[0] != 0 || mouse[1] != 0;
        if (moved) mousePointerEnabled = true;
        bool active = moved || mouse[2] != 0;
        for (unsigned i = 0; i < 8; ++i) active |= (mouseButtons[i] & 0x80) != 0;
        if (active && mousePointerEnabled) lastPad = false;
    }
}

unsigned FrontendButton(unsigned address, unsigned physical) {
    // Keyboard 2/3/4 use slot zero of Button4, Button0 and Start respectively.
    const auto& events = frontend::FrontendInputEvents();
    constexpr unsigned kButton4Event = 12;
    constexpr unsigned kButton0Event = 8;
    constexpr unsigned kStartEvent = 7;
    if (address == frontend::FrontendInputEventSlotAddress(events[kButton4Event], 0)) return physical || buttons[2];
    if (address == frontend::FrontendInputEventSlotAddress(events[kButton0Event], 0)) return physical || buttons[6];
    if (address == frontend::FrontendInputEventSlotAddress(events[kStartEvent], 0)) return physical || buttons[7];
    return physical;
}

void DescribeBinding(char* text) {
    if (GamepadIcons() == 3) return;
    static const char* stock[] = {" 2", " 3", " 4", " 5", " 6", " 7", " 8", " 9", " 10", " 1", " Up", " Down", " Left", " Right", "X Rotation", "Y Rotation", "X Axis", "Y Axis", "Z Axis", "Hat Switch"};
    static const char* xbox[] = {"B", "X", "Y", "LB", "RB", "View (Select)", "Menu (Start)", "Left stick", "Right stick", "A", "D-pad Up", "D-pad Down", "D-pad Left", "D-pad Right", "Right stick Left/Right", "Right stick Up/Down", "Left stick Left/Right", "Left stick Up/Down", "LT / RT", "D-pad"};
    static const char* ps[] = {"Circle", "Square", "Triangle", "L1", "R1", "Select", "Start", "L3", "R3", "Cross", "D-pad Up", "D-pad Down", "D-pad Left", "D-pad Right", "Right stick Left/Right", "Right stick Up/Down", "Left stick Left/Right", "Left stick Up/Down", "L2 / R2", "D-pad"};
    static const char* nintendo[] = {"B", "X", "Y", "L", "R", "Minus", "Plus", "Left stick", "Right stick", "A", "D-pad Up", "D-pad Down", "D-pad Left", "D-pad Right", "Right stick Left/Right", "Right stick Up/Down", "Left stick Left/Right", "Left stick Up/Down", "ZL / ZR", "D-pad"};
    for (unsigned i = 0; i < sizeof(stock) / sizeof(*stock); ++i) {
        if (std::strstr(text, stock[i])) {
            std::snprintf(text, 0x104, "%s", GamepadIcons() == 2 ? ps[i] : GamepadIcons() == 4 ? nintendo[i] : xbox[i]);
            return;
        }
    }
}

unsigned StartPrompt(unsigned original) {
    if (GamepadIcons() == 3) return original;
    return GamepadIcons() == 2 ? 0xdc64c04cu : 0xd18d4c4cu;
}
}  // namespace nfs::input::controller
