#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// The protected callback uses the native two-word cdecl packet. Its data can
// borrow an original caller argument cell, so Run does not copy that packet.
class ProtectedCalls {
public:
    using Callback = void(ValueStack* state, void* data);
    static int __attribute__((naked, noipa)) Run(
        ValueStack* state, Callback* callback, void* data);
    static int __attribute__((naked, noipa)) Call(
        ValueStack* state, Callback* callback, void* data, int oldTop, int handler);
    static void RestoreStackLimit(ValueStack* state);
};

}  // namespace nfs::lua
