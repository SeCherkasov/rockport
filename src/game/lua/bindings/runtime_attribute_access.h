#pragma once
#include "game/lua/state/value_stack.h"

namespace nfs::lua {
// GRuntimeInstance's name-based scalar/array/child read and typed store policy.
class RuntimeAttributeAccess final {
public:
    static int Read(ValueStack* state);
    static int Write(ValueStack* state);
private:
    struct Operation;
    static int ReadIncoming(volatile unsigned* argument);
    static int WriteIncoming(volatile unsigned* argument);
    static void ReadAttribute(void* payload);
    static void WriteAttribute(void* payload);
    static void ReleaseCursor(void* payload);
    static void ResolveInstance(Operation& operation);
    static const char* ArgumentName(ValueStack* state);
};
} // namespace nfs::lua
