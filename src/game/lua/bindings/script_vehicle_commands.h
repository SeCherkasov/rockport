#pragma once

namespace nfs::lua {

// Sends AIAction messages to the vehicle currently attached to a character.
class ScriptVehicleCommands final {
public:
    static void JackKnife(void* character);
    static void SetTrafficSpeed(void* character, unsigned first, unsigned second);
    static void JackKnifeIncoming(volatile unsigned* arguments);
    static void SetTrafficSpeedIncoming(volatile unsigned* arguments);
};

} // namespace nfs::lua
