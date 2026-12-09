#include "game/input/native_driving_input.h"
#include "game/math/scalar/interval.h"
#include "game/string/string.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>

namespace nfs::input::native {
namespace {
// UserProfile::ReadImage 005ACD30: header, career, version/name, music,
// display, car database, byte, pursuits, eleven session words, online tail.
constexpr unsigned kBindings = 0x10 + 0x59f9 + 4 + 0x20 + 0xf0 + 0x84 +
    0x8cc8 + 1 + 0xbd8 + 11 * 4 + 0x36;
constexpr unsigned kBindingBytes = kDrivingActions * 4 * sizeof(Binding);
PadDevice& RegisteredPad() {
    static PadDevice device;
    return device;
}

// FetchInput 6A8870 snaps both pedal endpoints before the direction and brake assists.
float PedalValue(float value) {
    constexpr float threshold = 0.05f; // data_008F876C
    if (value < threshold) return 0.0f;
    if (value > 1.0f - threshold) return 1.0f;
    return value;
}

float Evaluate(const Binding& binding, const DrivingDevices& devices) {
    if (binding.kind == 1)
        return binding.dik < devices.keys.size() && devices.keys[binding.dik] ? 1.0f : 0.0f;
    if (!devices.padConnected || binding.deviceIndex != 0) return 0;
    if (binding.kind == 2)
        return binding.object < devices.buttons.size() && devices.buttons[binding.object] ? 1.0f : 0.0f;
    if (binding.kind == 3)
        return binding.object < devices.hat.size() && devices.hat[binding.object] && !devices.hat[(binding.object+2)%4] ? 1.0f : 0.0f;
    if (binding.kind < 4 || binding.kind > 9) return 0;
    const unsigned axis=binding.kind<8 ? std::min(binding.object,2u) : binding.object;
    if(axis>=3)return 0;
    const auto& axes = binding.kind < 6 ? devices.axes : binding.kind < 8 ? devices.rotation : devices.sliders;
    return std::clamp(axes[axis] * ((binding.kind & 1u) ? 1.0f : -1.0f), 0.0f, 1.0f);
}
}
float DrivingPadAxis(unsigned reading, double deadzonePercent) {
    // ProcessDeviceState centres unsigned DI axes at 32767 inside the deadzone.
    // ActionBindingTable::Evaluate then subtracts the half-integer midpoint.
    double offset=double(reading)-32767.5;
    if(std::abs(offset)<=32767.5 * deadzonePercent / 100.0)offset=-.5;
    return static_cast<float>(offset*std::bit_cast<float>(0x38000080u));
}
const PadDevice& CurrentPadDevice() { return RegisteredPad(); }
void RegisterPadDevice(const char* name, bool hasPov, bool combinedTriggers) {
    auto& currentPad = RegisteredPad();
    const char* text = name ? name : "";
    if (currentPad.name == text && currentPad.combinedTriggers == combinedTriggers &&
        (FindPadLayout(currentPad.nameHash) != 11 || currentPad.layout == (hasPov ? 9u : 10u))) return;
    currentPad.name = text;
    currentPad.nameHash = str::HashUpper(text);
    // ApplyDefaultPadBindings 63CD80: known product name, then HasPadObjects
    // 628530 (EnumObjects DIDFT_POV=0x10), including the no-device fallback.
    currentPad.layout = FindPadLayout(currentPad.nameHash);
    if (currentPad.layout == 11) currentPad.layout = hasPov ? 9 : 10;
    currentPad.combinedTriggers = combinedTriggers;
}
unsigned RequestedPlayerGear(const DrivingFrame& frame,float signedSpeed,unsigned gear) {
    if(gear!=0 && signedSpeed<2.5f && frame.brake>0 && frame.throttle==0)return 0;
    if(gear==0 && signedSpeed>-5.f && (frame.brake==0 || frame.throttle>0))return 2;
    return gear;
}
PlayerDriveTranslation TranslatePlayerPedals(const DrivingFrame& frame,float signedSpeed,unsigned gear) {
    // Message table 8F6728: 1=left, 2=right; FetchInput 6A8870 publishes
    // right-left. Preserve that sign: positive chassis demand decreases
    // world yaw, which the original chase projection displays to the right.
    PlayerDriveTranslation out{frame.throttle,frame.brake,frame.steering,gear};
    // 69CEF0 rereads the engaged gear after requesting the direction change.
    if(out.gear==0)std::swap(out.throttle,out.brake);
    // FetchInput applies the low-speed brake assist (69CD70) after choosing gear.
    if(frame.throttle==0 && frame.brake==0 && (out.gear==0 || signedSpeed<8.f)) {
        const float fraction=math::InverseLerp_401ae0(out.gear==0 ? -signedSpeed : signedSpeed,0.f,out.gear==0 ? 10.f : 8.f);
        out.brake=1.f-.75f*fraction;
    }
    if(frame.handbrake!=0)out.brake=0;
    return out;
}

PlayerDriveTranslation TranslatePlayerDriving(const DrivingFrame& frame,float signedSpeed,unsigned gear) {
    return TranslatePlayerPedals(frame,signedSpeed,RequestedPlayerGear(frame,signedSpeed,gear));
}

DrivingInput::DrivingInput() { Configure(); }

void DrivingInput::ApplyPadDefaults() {
    padHash_ = CurrentPadDevice().nameHash;
    for (unsigned action = 0; action < kDrivingActions; ++action) {
        const auto* pad = PadLayout(CurrentPadDevice().layout, action);
        bindings_[action][2] = pad[0]; bindings_[action][3] = pad[1];
    }
}
bool DrivingInput::Configure(std::span<const std::uint8_t> profile) {
    if (!profile.empty() && profile.size() < kBindings + 4 + kBindingBytes) return false;
    // Scan codes of 008F6D80, including the two original secondary bindings.
    constexpr unsigned keyboard[kDrivingActions]{0xc8,0xd0,0xcb,0xcd,0x39,0x9d,0x38,0x1d,0x2a,
        0x13,0x1c,0x30,0x32,0x0f,0x14,0x2e,0x26,0x19,1};
    for (unsigned action = 0; action < kDrivingActions; ++action) {
        bindings_[action] = {};
        bindings_[action][0] = {1, {keyboard[action]}, 0};
    }
    bindings_[5][1] = {1, {0x22}, 0};
    bindings_[6][1] = {1, {0x2d}, 0};
    ApplyPadDefaults();
    if (!profile.empty()) {
        std::uint32_t savedPadHash;
        std::memcpy(&savedPadHash, profile.data() + kBindings, 4);
        for (unsigned action = 0; action < kDrivingActions; ++action) {
            std::array<Binding, 4> saved;
            std::memcpy(saved.data(), profile.data() + kBindings + 4 + action * 48, 48);
            // ReadProfile restores all saved bindings, then 63CD80 replaces
            // only the pad half if NameHash_634DA0 differs and is nonzero.
            bindings_[action][0] = saved[0]; bindings_[action][1] = saved[1];
            if (savedPadHash == padHash_ || padHash_ == 0) {
                bindings_[action][2] = saved[2]; bindings_[action][3] = saved[3];
            }
        }
    }
    held_.fill(false);
    turnHeld_.fill(false);
    sampled_=false;
    return true;
}

bool DrivingInput::WriteProfileBindings(std::span<std::uint8_t> profile) const {
    if(profile.size()<kBindings+4+kBindingBytes) return false;
    const std::uint32_t padHash=CurrentPadDevice().nameHash;
    std::memcpy(profile.data()+kBindings,&padHash,sizeof(padHash));
    static_assert(sizeof(bindings_)==kBindingBytes);
    std::memcpy(profile.data()+kBindings+4,bindings_.data(),kBindingBytes);
    return true;
}

DrivingFrame DrivingInput::Update(const DrivingDevices& devices) {
    if (padHash_ != CurrentPadDevice().nameHash && CurrentPadDevice().nameHash != 0)
        ApplyPadDefaults();
    DrivingFrame frame;
    for (unsigned action = 0; action < kDrivingActions; ++action) {
        auto& state = frame.actions[action];
        for (const auto& binding : bindings_[action]) {
            state.value = std::max(state.value, Evaluate(binding, devices));
            if (binding.kind == 1 && binding.dik < devices.pressedKeys.size())
                state.pressed |= devices.pressedKeys[binding.dik];
        }
        // RefreshValues / PollInput 642C90 / 6448E0: shift messages use
        // rising-edge bindings with a half-scale threshold in every driving map.
        const bool shift = action == unsigned(DrivingAction::ShiftUp) || action == unsigned(DrivingAction::ShiftDown);
        state.held = shift ? state.value >= 0.5f : state.value > 0.0f;
        if(shift)state.pressed=sampled_ && state.held && !held_[action];
        else state.pressed |= state.held && !held_[action];
        state.released = !state.held && held_[action];
        held_[action] = state.held;
    }
    // The analogue STEER actions and the type-1 TURN actions share input
    // channels. 69CFE0 dispatches only the latter to the human drag navigator.
    for(unsigned side=0;side<2;++side){
        const auto action=side==0?DrivingAction::SteerLeft:DrivingAction::SteerRight;
        const bool held=frame[action].value>=0.5f;
        frame.dragTurns[side]=sampled_ && held && !turnHeld_[side];
        turnHeld_[side]=held;
    }
    sampled_=true;
    frame.throttle = PedalValue(frame[DrivingAction::Gas].value);
    frame.brake = PedalValue(frame[DrivingAction::Brake].value);
    frame.steering = frame[DrivingAction::SteerRight].value - frame[DrivingAction::SteerLeft].value;
    frame.handbrake = frame[DrivingAction::Handbrake].value;
    return frame;
}
} // namespace nfs::input::native
