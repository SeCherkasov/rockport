#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Looks up named members relative to an indexed receiver. A successful Call
// places that receiver after the callable and requests exactly one result.
class IndexedMethodInvocation {
public:
    static int __attribute__((naked, noipa)) Find(
        ValueStack* state, int index, const char* name);
    static int __attribute__((naked, noipa)) Call(
        ValueStack* state, int index, const char* name);

private:
    static int FindIncoming(volatile unsigned* incoming);
    static int CallIncoming(volatile unsigned* incoming);
};

}  // namespace nfs::lua
