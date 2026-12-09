#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Event messages expose a registry-backed sender and a live simulation element.
class MessageObjectPublication final {
public:
    static void __attribute__((naked, noipa)) Publish(ValueStack* state, const void* message);
    struct Arguments;
    static void __attribute__((noipa)) PublishIncoming(const volatile Arguments* original);

private:
    struct Message;
    static void PushSender(ValueStack* state, const volatile Message* message);
    static void PushElement(ValueStack* state, const volatile Message* message);
};

} // namespace nfs::lua
