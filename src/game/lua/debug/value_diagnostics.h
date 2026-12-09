#pragma once

#include "game/lua/memory/thread_storage.h"

namespace nfs::lua {

// Resolves a failing value to its Lua register origin and raises the operation
// diagnostic. The legacy entries retain their original borrowed argument cells.
class ValueDiagnostics final {
public:
    static const char* Describe(CallFrame* frame, int index, const char** name);
    static int __attribute__((naked, noipa)) RaiseTypeError(
        ValueStack* state, const Value* value, const char* operation);
    static const char* DescribeIncoming(CallFrame* frame, volatile unsigned* cells);

private:
    static int RaiseIncoming(volatile unsigned* cells);
};

}  // namespace nfs::lua
