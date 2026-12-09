#include "game/input/bindings/action_binding_runtime.h"
#if defined(__i386__)
#include "game/input/bindings/pad_registrations.h"
#include "game/string/string.h"

#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include <bit>
#endif

namespace nfs::input {
namespace {

struct DeviceLayout {
    unsigned hash;    // of the DirectInput product name
    unsigned layout;
};

const DeviceLayout kDevices[] = {
    { 0x2829b425,  0 },  // Logitech WingMan RumblePad USB
    { 0x3f5996e0,  1 },  // XBOX 360 For Windows (Controller)
    { 0x5fb6ccba,  2 },  // Logitech Driving Force USB
    { 0x48c6c364,  3 },  // Logitech WingMan Precision USB Gamepad
    { 0x6006c8bc,  4 },  // Logitech Dual Action USB
    { 0x2e19c5a5,  4 },  // Logitech Cordless Rumblepad 2 USB
    { 0x89e99e26,  4 },  // Logitech RumblePad 2 USB
    { 0x79046f57,  5 },  // Logitech WingMan Cordless Gamepad USB
    { 0xadde9f04,  6 },  // Logitech MOMO Racing USB
    { 0xb84bc4e5,  7 },  // Logitech WingMan Formula Force GP USB
    { 0xb7c24363,  8 },  // Logitech WingMan Gamepad Extreme (USB)
};

constexpr unsigned kDeviceCount = sizeof(kDevices) / sizeof(kDevices[0]);

// The pad bindings themselves: layout, action, and the two bindings an action
// can have. A binding of { 0, 0, 0 } is an action this device does not bind.
//
// The `kind` field is decoded by the dispatch at 0x006280C0: 2 is a button, 3
// is the hat, and 4 through 9 are the axes with a direction. `object` is the
// index of the button or axis; `dik` is the keyboard scan code and stays zero
// throughout this table, which is the whole point of it being the pad half.
const Binding kLayouts[][kBoundActionCount][2] = {
    // [ 0] Logitech WingMan RumblePad USB
    {
        { { 2,   0, 1 }, { 0,   0, 0 } },  // GAME_ACTION_GAS
        { { 2,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_BRAKE
        { { 4,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_STEERLEFT
        { { 5,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_STEERRIGHT
        { { 2,   0, 6 }, { 0,   0, 0 } },  // GAME_ACTION_HANDBRAKE
        { { 2,   0, 4 }, { 0,   0, 0 } },  // GAME_ACTION_GAMEBREAKER
        { { 2,   0, 7 }, { 0,   0, 0 } },  // GAME_ACTION_NOS
        { { 2,   0, 2 }, { 0,   0, 0 } },  // GAME_ACTION_SHIFTDOWN
        { { 2,   0, 5 }, { 0,   0, 0 } },  // GAME_ACTION_SHIFTUP
        { { 2,   0, 3 }, { 0,   0, 0 } },  // GAME_ACTION_RESET
        { { 3,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_ENGAGE_EVENT
        { { 3,   0, 2 }, { 0,   0, 0 } },  // HUDACTION_PAD_DOWN
        { { 3,   0, 3 }, { 0,   0, 0 } },  // HUDACTION_PAD_LEFT
        { { 3,   0, 1 }, { 0,   0, 0 } },  // HUDACTION_PAD_RIGHT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_B2
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_CHANGE
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_LOOKBACK
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_PULLBACK
        { { 2,   0, 8 }, { 0,   0, 0 } },  // HUDACTION_PAUSEREQUEST
        { { 3,   0, 3 }, { 4,   0, 0 } },  // FE_ACTION_LEFT
        { { 3,   0, 1 }, { 5,   0, 0 } },  // FE_ACTION_RIGHT
        { { 3,   0, 0 }, { 4,   0, 1 } },  // FE_ACTION_UP
        { { 3,   0, 2 }, { 5,   0, 1 } },  // FE_ACTION_DOWN
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_SKIPNIS
    },
    // [ 1] XBOX 360 For Windows (Controller)
    {
        { { 4,   0, 2 }, { 0,   0, 0 } },  // GAME_ACTION_GAS
        { { 5,   0, 2 }, { 0,   0, 0 } },  // GAME_ACTION_BRAKE
        { { 4,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_STEERLEFT
        { { 5,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_STEERRIGHT
        { { 2,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_HANDBRAKE
        { { 2,   0, 2 }, { 0,   0, 0 } },  // GAME_ACTION_GAMEBREAKER
        { { 2,   0, 1 }, { 0,   0, 0 } },  // GAME_ACTION_NOS
        { { 7,   0, 1 }, { 0,   0, 0 } },  // GAME_ACTION_SHIFTDOWN
        { { 6,   0, 1 }, { 0,   0, 0 } },  // GAME_ACTION_SHIFTUP
        { { 2,   0, 6 }, { 0,   0, 0 } },  // GAME_ACTION_RESET
        { { 3,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_ENGAGE_EVENT
        { { 3,   0, 2 }, { 0,   0, 0 } },  // HUDACTION_PAD_DOWN
        { { 3,   0, 3 }, { 0,   0, 0 } },  // HUDACTION_PAD_LEFT
        { { 3,   0, 1 }, { 0,   0, 0 } },  // HUDACTION_PAD_RIGHT
        { { 2,   0, 8 }, { 0,   0, 0 } },  // FE_ACTION_B2
        { { 2,   0, 4 }, { 0,   0, 0 } },  // CAM_ACTION_CHANGE
        { { 2,   0, 3 }, { 0,   0, 0 } },  // CAM_ACTION_LOOKBACK
        { { 2,   0, 5 }, { 0,   0, 0 } },  // CAM_ACTION_PULLBACK
        { { 2,   0, 7 }, { 0,   0, 0 } },  // HUDACTION_PAUSEREQUEST
        { { 3,   0, 3 }, { 4,   0, 0 } },  // FE_ACTION_LEFT
        { { 3,   0, 1 }, { 5,   0, 0 } },  // FE_ACTION_RIGHT
        { { 3,   0, 0 }, { 4,   0, 1 } },  // FE_ACTION_UP
        { { 3,   0, 2 }, { 5,   0, 1 } },  // FE_ACTION_DOWN
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_SKIPNIS
    },
    // [ 2] Logitech Driving Force USB
    {
        { { 4,   0, 1 }, { 2,   0, 0 } },  // GAME_ACTION_GAS
        { { 6,   0, 2 }, { 2,   0, 2 } },  // GAME_ACTION_BRAKE
        { { 4,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_STEERLEFT
        { { 5,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_STEERRIGHT
        { { 2,   0, 1 }, { 0,   0, 0 } },  // GAME_ACTION_HANDBRAKE
        { { 2,   0, 3 }, { 0,   0, 0 } },  // GAME_ACTION_GAMEBREAKER
        { { 2,   0, 7 }, { 0,   0, 0 } },  // GAME_ACTION_NOS
        { { 2,   0, 5 }, { 2,   0, 11 } },  // GAME_ACTION_SHIFTDOWN
        { { 2,   0, 4 }, { 2,   0, 10 } },  // GAME_ACTION_SHIFTUP
        { { 2,   0, 6 }, { 0,   0, 0 } },  // GAME_ACTION_RESET
        { { 3,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_ENGAGE_EVENT
        { { 3,   0, 2 }, { 0,   0, 0 } },  // HUDACTION_PAD_DOWN
        { { 3,   0, 3 }, { 0,   0, 0 } },  // HUDACTION_PAD_LEFT
        { { 3,   0, 1 }, { 0,   0, 0 } },  // HUDACTION_PAD_RIGHT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_B2
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_CHANGE
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_LOOKBACK
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_PULLBACK
        { { 2,   0, 9 }, { 0,   0, 0 } },  // HUDACTION_PAUSEREQUEST
        { { 3,   0, 3 }, { 0,   0, 0 } },  // FE_ACTION_LEFT
        { { 3,   0, 1 }, { 0,   0, 0 } },  // FE_ACTION_RIGHT
        { { 3,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_UP
        { { 3,   0, 2 }, { 0,   0, 0 } },  // FE_ACTION_DOWN
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_SKIPNIS
    },
    // [ 3] Logitech WingMan Precision USB Gamepad
    {
        { { 2,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_GAS
        { { 2,   0, 2 }, { 0,   0, 0 } },  // GAME_ACTION_BRAKE
        { { 4,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_STEERLEFT
        { { 5,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_STEERRIGHT
        { { 2,   0, 4 }, { 0,   0, 0 } },  // GAME_ACTION_HANDBRAKE
        { { 2,   0, 1 }, { 0,   0, 0 } },  // GAME_ACTION_GAMEBREAKER
        { { 2,   0, 5 }, { 0,   0, 0 } },  // GAME_ACTION_NOS
        { { 0,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_SHIFTDOWN
        { { 0,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_SHIFTUP
        { { 0,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_RESET
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_ENGAGE_EVENT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_PAD_DOWN
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_PAD_LEFT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_PAD_RIGHT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_B2
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_CHANGE
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_LOOKBACK
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_PULLBACK
        { { 2,   0, 3 }, { 0,   0, 0 } },  // HUDACTION_PAUSEREQUEST
        { { 0,   0, 0 }, { 4,   0, 0 } },  // FE_ACTION_LEFT
        { { 0,   0, 0 }, { 5,   0, 0 } },  // FE_ACTION_RIGHT
        { { 0,   0, 0 }, { 4,   0, 1 } },  // FE_ACTION_UP
        { { 0,   0, 0 }, { 5,   0, 1 } },  // FE_ACTION_DOWN
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_SKIPNIS
    },
    // [ 4] Logitech Dual Action USB, Logitech Cordless Rumblepad 2 USB, Logitech RumblePad 2 USB
    {
        { { 2,   0, 1 }, { 6,   0, 2 } },  // GAME_ACTION_GAS
        { { 2,   0, 0 }, { 7,   0, 2 } },  // GAME_ACTION_BRAKE
        { { 4,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_STEERLEFT
        { { 5,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_STEERRIGHT
        { { 2,   0, 5 }, { 0,   0, 0 } },  // GAME_ACTION_HANDBRAKE
        { { 2,   0, 2 }, { 0,   0, 0 } },  // GAME_ACTION_GAMEBREAKER
        { { 2,   0, 4 }, { 0,   0, 0 } },  // GAME_ACTION_NOS
        { { 2,   0, 6 }, { 0,   0, 0 } },  // GAME_ACTION_SHIFTDOWN
        { { 2,   0, 7 }, { 0,   0, 0 } },  // GAME_ACTION_SHIFTUP
        { { 2,   0, 8 }, { 0,   0, 0 } },  // GAME_ACTION_RESET
        { { 3,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_ENGAGE_EVENT
        { { 3,   0, 2 }, { 0,   0, 0 } },  // HUDACTION_PAD_DOWN
        { { 3,   0, 3 }, { 0,   0, 0 } },  // HUDACTION_PAD_LEFT
        { { 3,   0, 1 }, { 0,   0, 0 } },  // HUDACTION_PAD_RIGHT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_B2
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_CHANGE
        { { 2,   0, 3 }, { 0,   0, 0 } },  // CAM_ACTION_LOOKBACK
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_PULLBACK
        { { 2,   0, 9 }, { 0,   0, 0 } },  // HUDACTION_PAUSEREQUEST
        { { 3,   0, 3 }, { 4,   0, 0 } },  // FE_ACTION_LEFT
        { { 3,   0, 1 }, { 5,   0, 0 } },  // FE_ACTION_RIGHT
        { { 3,   0, 0 }, { 4,   0, 1 } },  // FE_ACTION_UP
        { { 3,   0, 2 }, { 5,   0, 1 } },  // FE_ACTION_DOWN
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_SKIPNIS
    },
    // [ 5] Logitech WingMan Cordless Gamepad USB
    {
        { { 2,   0, 1 }, { 0,   0, 0 } },  // GAME_ACTION_GAS
        { { 2,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_BRAKE
        { { 4,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_STEERLEFT
        { { 5,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_STEERRIGHT
        { { 2,   0, 7 }, { 0,   0, 0 } },  // GAME_ACTION_HANDBRAKE
        { { 2,   0, 2 }, { 0,   0, 0 } },  // GAME_ACTION_GAMEBREAKER
        { { 2,   0, 10 }, { 0,   0, 0 } },  // GAME_ACTION_NOS
        { { 2,   0, 9 }, { 0,   0, 0 } },  // GAME_ACTION_SHIFTDOWN
        { { 2,   0, 6 }, { 0,   0, 0 } },  // GAME_ACTION_SHIFTUP
        { { 2,   0, 3 }, { 0,   0, 0 } },  // GAME_ACTION_RESET
        { { 3,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_ENGAGE_EVENT
        { { 3,   0, 2 }, { 0,   0, 0 } },  // HUDACTION_PAD_DOWN
        { { 3,   0, 3 }, { 0,   0, 0 } },  // HUDACTION_PAD_LEFT
        { { 3,   0, 1 }, { 0,   0, 0 } },  // HUDACTION_PAD_RIGHT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_B2
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_CHANGE
        { { 2,   0, 4 }, { 0,   0, 0 } },  // CAM_ACTION_LOOKBACK
        { { 2,   0, 5 }, { 0,   0, 0 } },  // CAM_ACTION_PULLBACK
        { { 2,   0, 8 }, { 0,   0, 0 } },  // HUDACTION_PAUSEREQUEST
        { { 3,   0, 3 }, { 4,   0, 0 } },  // FE_ACTION_LEFT
        { { 3,   0, 1 }, { 5,   0, 0 } },  // FE_ACTION_RIGHT
        { { 3,   0, 0 }, { 4,   0, 1 } },  // FE_ACTION_UP
        { { 3,   0, 2 }, { 5,   0, 1 } },  // FE_ACTION_DOWN
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_SKIPNIS
    },
    // [ 6] Logitech MOMO Racing USB
    {
        { { 8,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_GAS
        { { 9,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_BRAKE
        { { 4,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_STEERLEFT
        { { 5,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_STEERRIGHT
        { { 2,   0, 7 }, { 0,   0, 0 } },  // GAME_ACTION_HANDBRAKE
        { { 2,   0, 3 }, { 0,   0, 0 } },  // GAME_ACTION_GAMEBREAKER
        { { 2,   0, 5 }, { 0,   0, 0 } },  // GAME_ACTION_NOS
        { { 2,   0, 0 }, { 2,   0, 9 } },  // GAME_ACTION_SHIFTDOWN
        { { 2,   0, 1 }, { 2,   0, 8 } },  // GAME_ACTION_SHIFTUP
        { { 0,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_RESET
        { { 2,   0, 4 }, { 0,   0, 0 } },  // HUDACTION_ENGAGE_EVENT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_PAD_DOWN
        { { 2,   0, 2 }, { 0,   0, 0 } },  // HUDACTION_PAD_LEFT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_PAD_RIGHT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_B2
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_CHANGE
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_LOOKBACK
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_PULLBACK
        { { 2,   0, 6 }, { 0,   0, 0 } },  // HUDACTION_PAUSEREQUEST
        { { 4,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_LEFT
        { { 5,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_RIGHT
        { { 8,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_UP
        { { 9,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_DOWN
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_SKIPNIS
    },
    // [ 7] Logitech WingMan Formula Force GP USB
    {
        { { 8,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_GAS
        { { 9,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_BRAKE
        { { 4,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_STEERLEFT
        { { 5,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_STEERRIGHT
        { { 2,   0, 4 }, { 0,   0, 0 } },  // GAME_ACTION_HANDBRAKE
        { { 2,   0, 3 }, { 0,   0, 0 } },  // GAME_ACTION_GAMEBREAKER
        { { 2,   0, 5 }, { 0,   0, 0 } },  // GAME_ACTION_NOS
        { { 2,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_SHIFTDOWN
        { { 2,   0, 1 }, { 0,   0, 0 } },  // GAME_ACTION_SHIFTUP
        { { 0,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_RESET
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_ENGAGE_EVENT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_PAD_DOWN
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_PAD_LEFT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_PAD_RIGHT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_B2
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_CHANGE
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_LOOKBACK
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_PULLBACK
        { { 2,   0, 2 }, { 0,   0, 0 } },  // HUDACTION_PAUSEREQUEST
        { { 4,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_LEFT
        { { 5,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_RIGHT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_UP
        { { 0,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_DOWN
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_SKIPNIS
    },
    // [ 8] Logitech WingMan Gamepad Extreme (USB)
    {
        { { 2,   0, 1 }, { 0,   0, 0 } },  // GAME_ACTION_GAS
        { { 2,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_BRAKE
        { { 3,   0, 3 }, { 0,   0, 0 } },  // GAME_ACTION_STEERLEFT
        { { 3,   0, 1 }, { 0,   0, 0 } },  // GAME_ACTION_STEERRIGHT
        { { 2,   0, 6 }, { 0,   0, 0 } },  // GAME_ACTION_HANDBRAKE
        { { 2,   0, 4 }, { 0,   0, 0 } },  // GAME_ACTION_GAMEBREAKER
        { { 2,   0, 7 }, { 0,   0, 0 } },  // GAME_ACTION_NOS
        { { 2,   0, 2 }, { 0,   0, 0 } },  // GAME_ACTION_SHIFTDOWN
        { { 2,   0, 5 }, { 0,   0, 0 } },  // GAME_ACTION_SHIFTUP
        { { 2,   0, 3 }, { 0,   0, 0 } },  // GAME_ACTION_RESET
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_ENGAGE_EVENT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_PAD_DOWN
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_PAD_LEFT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_PAD_RIGHT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_B2
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_CHANGE
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_LOOKBACK
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_PULLBACK
        { { 2,   0, 8 }, { 0,   0, 0 } },  // HUDACTION_PAUSEREQUEST
        { { 3,   0, 3 }, { 4,   0, 0 } },  // FE_ACTION_LEFT
        { { 3,   0, 1 }, { 5,   0, 0 } },  // FE_ACTION_RIGHT
        { { 3,   0, 0 }, { 4,   0, 1 } },  // FE_ACTION_UP
        { { 3,   0, 2 }, { 5,   0, 1 } },  // FE_ACTION_DOWN
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_SKIPNIS
    },
    // [ 9] the fallback taken when 0x00628530 answers non-zero
    {
        { { 2,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_GAS
        { { 2,   0, 2 }, { 0,   0, 0 } },  // GAME_ACTION_BRAKE
        { { 4,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_STEERLEFT
        { { 5,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_STEERRIGHT
        { { 2,   0, 1 }, { 0,   0, 0 } },  // GAME_ACTION_HANDBRAKE
        { { 2,   0, 3 }, { 0,   0, 0 } },  // GAME_ACTION_GAMEBREAKER
        { { 2,   0, 6 }, { 0,   0, 0 } },  // GAME_ACTION_NOS
        { { 0,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_SHIFTDOWN
        { { 0,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_SHIFTUP
        { { 2,   0, 5 }, { 0,   0, 0 } },  // GAME_ACTION_RESET
        { { 3,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_ENGAGE_EVENT
        { { 3,   0, 2 }, { 0,   0, 0 } },  // HUDACTION_PAD_DOWN
        { { 3,   0, 3 }, { 0,   0, 0 } },  // HUDACTION_PAD_LEFT
        { { 3,   0, 1 }, { 0,   0, 0 } },  // HUDACTION_PAD_RIGHT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_B2
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_CHANGE
        { { 2,   0, 4 }, { 0,   0, 0 } },  // CAM_ACTION_LOOKBACK
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_PULLBACK
        { { 2,   0, 7 }, { 0,   0, 0 } },  // HUDACTION_PAUSEREQUEST
        { { 3,   0, 3 }, { 4,   0, 0 } },  // FE_ACTION_LEFT
        { { 3,   0, 1 }, { 5,   0, 0 } },  // FE_ACTION_RIGHT
        { { 3,   0, 0 }, { 4,   0, 1 } },  // FE_ACTION_UP
        { { 3,   0, 2 }, { 5,   0, 1 } },  // FE_ACTION_DOWN
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_SKIPNIS
    },
    // [10] the fallback taken when 0x00628530 answers zero
    {
        { { 2,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_GAS
        { { 2,   0, 2 }, { 0,   0, 0 } },  // GAME_ACTION_BRAKE
        { { 4,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_STEERLEFT
        { { 5,   0, 0 }, { 0,   0, 0 } },  // GAME_ACTION_STEERRIGHT
        { { 2,   0, 1 }, { 0,   0, 0 } },  // GAME_ACTION_HANDBRAKE
        { { 2,   0, 3 }, { 0,   0, 0 } },  // GAME_ACTION_GAMEBREAKER
        { { 2,   0, 6 }, { 0,   0, 0 } },  // GAME_ACTION_NOS
        { { 5,   0, 1 }, { 0,   0, 0 } },  // GAME_ACTION_SHIFTDOWN
        { { 4,   0, 1 }, { 0,   0, 0 } },  // GAME_ACTION_SHIFTUP
        { { 2,   0, 5 }, { 0,   0, 0 } },  // GAME_ACTION_RESET
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_ENGAGE_EVENT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_PAD_DOWN
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_PAD_LEFT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_PAD_RIGHT
        { { 0,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_B2
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_CHANGE
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_LOOKBACK
        { { 0,   0, 0 }, { 0,   0, 0 } },  // CAM_ACTION_PULLBACK
        { { 2,   0, 9 }, { 0,   0, 0 } },  // HUDACTION_PAUSEREQUEST
        { { 4,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_LEFT
        { { 5,   0, 0 }, { 0,   0, 0 } },  // FE_ACTION_RIGHT
        { { 4,   0, 1 }, { 0,   0, 0 } },  // FE_ACTION_UP
        { { 5,   0, 1 }, { 0,   0, 0 } },  // FE_ACTION_DOWN
        { { 0,   0, 0 }, { 0,   0, 0 } },  // HUDACTION_SKIPNIS
    },
};

constexpr unsigned kLayoutCount = sizeof(kLayouts) / sizeof(kLayouts[0]);
static_assert(kLayoutCount == 11, "");

// The two fallbacks. Which one a device without a layout of its own gets is
// decided by the registry enumeration predicate; its physical result is AL.
constexpr unsigned kFallbackTrue = 9;
constexpr unsigned kFallbackFalse = 10;

#if defined(__i386__)
void CopyDefault(volatile Binding& destination, const volatile Binding& source) {
    const unsigned kind = source.kind;
    destination.kind = kind;
    const unsigned device = source.deviceIndex;
    const unsigned object = source.object;
    destination.deviceIndex = device;
    destination.object = object;
}
#endif

}  // namespace

unsigned FindPadLayout(unsigned hash) {
    for (unsigned i = 0; i < kDeviceCount; ++i) {
        if (kDevices[i].hash == hash) {
            return kDevices[i].layout;
        }
    }
    return kLayoutCount;
}

const Binding* PadLayout(unsigned layout, unsigned action) {
    return kLayouts[layout][action];
}

#if defined(__i386__)
void ActionBindingTable::ApplyPadDefaults() {
    const unsigned device = reinterpret_cast<unsigned>(PadRegistrations::Global().slots[0]);
    unsigned name;
    if (device == 0u || device + 4u == 0u) {
        name = NFS_AT(sharedZeroSentinel);
    } else {
        name = device + 0x114u;
    }
    unsigned layout = kLayoutCount;
    if (name != 0u) {
        layout = FindPadLayout(str::HashUpper(reinterpret_cast<const char*>(name)));
    }
    if (layout == kLayoutCount) {
        layout = DeviceRegistry::HasPadObjects() != 0u ? kFallbackTrue : kFallbackFalse;
    }

    unsigned cursor = Opaque(reinterpret_cast<unsigned>(this) + 0x28u);
    const unsigned end = Opaque(reinterpret_cast<unsigned>(this) + 0x508u);
    const Binding (*source)[2] = kLayouts[layout];
    do {
        CopyDefault(*reinterpret_cast<volatile Binding*>(cursor - 12u), (*source)[0]);
        CopyDefault(*reinterpret_cast<volatile Binding*>(cursor), (*source)[1]);
        cursor += sizeof(ActionBinding);
        ++source;
    } while (std::bit_cast<int>(cursor) < std::bit_cast<int>(end));
}
#endif

}  // namespace nfs::input
