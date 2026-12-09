#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

class ProtectedInvocation {
public:
    static int __attribute__((naked, noipa)) Call(
        ValueStack* state, int arguments, int results, int handler);
    static int __attribute__((naked, noipa)) CallHost(
        ValueStack* state, void* function, void* data);
    // Native protected callbacks retain their original two argument cells.
    static void __attribute__((naked, noipa)) InvokeStack(ValueStack* state, void* record);
    static void __attribute__((naked, noipa)) InvokeHost(ValueStack* state, void* record);
};

}  // namespace nfs::lua
