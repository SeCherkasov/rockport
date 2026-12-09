#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Load a chunk, keep every protected result, and report the resulting status.
class ChunkExecution {
public:
    static int __attribute__((noipa, optimize("no-optimize-sibling-calls"))) ExecuteFile(
        ValueStack* state, const char* name);
    static int __attribute__((noipa, optimize("no-optimize-sibling-calls"))) ExecuteBuffer(
        ValueStack* state, const char* bytes, unsigned length, const char* name);
    static int __attribute__((noipa, optimize("no-optimize-sibling-calls"))) ExecuteText(
        ValueStack* state, const char* text);
    static int Finish(ValueStack* state, int status);
    static void Report(ValueStack* state, int status);
};

}  // namespace nfs::lua
