#pragma once

#include "game/input/bindings/action_binding_runtime.h"
#include <array>
#include <cstdint>
#include <span>
#include <string>

namespace nfs::input::native {
// The first 19 records of the original action table (008F6D80).
enum class DrivingAction : unsigned {
    Gas, Brake, SteerLeft, SteerRight, Handbrake, Gamebreaker, Nos,
    ShiftDown, ShiftUp, Reset, EngageEvent, HudDown, HudLeft, HudRight,
    Action2, ChangeCamera, LookBack, PullBack, Pause, Count
};
inline constexpr unsigned kDrivingActions = static_cast<unsigned>(DrivingAction::Count);
struct ActionState { float value = 0; bool held = false, pressed = false, released = false; };
struct DrivingFrame {
    std::array<ActionState, kDrivingActions> actions{};
    float throttle = 0, brake = 0, steering = 0, handbrake = 0;
    std::array<bool,2> dragTurns{}; // GAMEACTION_TURNLEFT, then TURNRIGHT.
    // The mapping appends kind 9 before kind 10. FetchInput keeps the last shift.
    int ShiftCommand() const {
        if ((*this)[DrivingAction::ShiftDown].pressed) return -1;
        return (*this)[DrivingAction::ShiftUp].pressed ? 1 : 0;
    }
    const ActionState& operator[](DrivingAction action) const { return actions[static_cast<unsigned>(action)]; }
};
// Player-only InputPlayer::ApplyDirectionAssist (69CEF0) translation.
// Signed speed is the velocity magnitude, signed by its forward-axis dot product.
struct PlayerDriveTranslation {
    float throttle=0,brake=0,steering=0;
    unsigned gear=2;
};
PlayerDriveTranslation TranslatePlayerPedals(const DrivingFrame&,float signedSpeed,unsigned engagedGear);
unsigned RequestedPlayerGear(const DrivingFrame&,float signedSpeed,unsigned gear);
PlayerDriveTranslation TranslatePlayerDriving(const DrivingFrame&,float signedSpeed,unsigned gear);

// First registered pad, matching DeviceRegistry and NameHash_634DA0. The SDL
// backend exposes six DI axes and a POV; XInput exposes combined triggers.
struct PadDevice {
    std::string name;
    unsigned nameHash = 0xffffffffu, layout = 10;
    bool combinedTriggers = false;
};
const PadDevice& CurrentPadDevice();
void RegisterPadDevice(const char* name, bool hasPov, bool combinedTriggers = false);

// Device-neutral sample in DI axis order X,Y,Z,Rx,Ry,Rz.
struct DrivingDevices {
    std::array<bool, 256> keys{};
    std::array<bool, 256> pressedKeys{};
    std::array<bool, 11> buttons{};
    std::array<bool, 4> hat{};
    std::array<float, 3> axes{}, rotation{}, sliders{};
    bool padConnected = false;
};
// DIJOYSTATE sample, including the user-configured stick deadzone.
float DrivingPadAxis(unsigned reading, double deadzonePercent = 0);
class DrivingInput {
public:
    DrivingInput();
    // Accepts the validated primary UserProfile image, without MC02 headers.
    // An empty image selects keyboard and current-device pad defaults.
    bool Configure(std::span<const std::uint8_t> profile = {});
    bool WriteProfileBindings(std::span<std::uint8_t> profile) const;
    DrivingFrame Update(const DrivingDevices& devices);
private:
    void ApplyPadDefaults();
    unsigned padHash_ = 0xffffffffu;
    std::array<std::array<Binding, 4>, kDrivingActions> bindings_{};
    std::array<bool, kDrivingActions> held_{};
    std::array<bool,2> turnHeld_{};
    bool sampled_=false;
};
} // namespace nfs::input::native
