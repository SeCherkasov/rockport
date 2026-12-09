#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Publish a live simulation object named by a gameplay event's payload.
class SimableEventPublication final {
public:
    static void __attribute__((naked, noipa)) Racer(ValueStack* state, const void* event);
    static void __attribute__((naked, noipa)) Perpetrator(ValueStack* state, const void* event);
    struct Arguments;
    static void __attribute__((noipa)) PublishIncoming(
        const volatile Arguments* original, bool perpetrator);

private:
    struct Event;
    static void PushObject(ValueStack* state, const volatile Event* event);
};

} // namespace nfs::lua
