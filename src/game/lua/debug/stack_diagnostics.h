#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Builds the debugger's stack-value lines and auxiliary-library locations.
class StackDiagnostics {
public:
    static void Describe(ValueStack* state);
    static void Where(ValueStack* state, int level);
    static void* DescribeAndReturnNull(ValueStack* state);

private:
    static void WriteIndices(char* output, int count);
    static void WriteValues(ValueStack* state, char* output, int count);
};

}  // namespace nfs::lua
