#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Error propagation uses the game's native jump records; no C++ exception or
// automatic-object lifetime may replace that nonlocal transfer.
class RuntimeError {
public:
    // Native606930 diagnoses by the third byte of each runtime type name.
    static int Ordering(ValueStack* state, const Value* first, const Value* second);
    [[noreturn]] static void Throw(ValueStack* state, int status);
    [[noreturn]] static void Raise(ValueStack* state);
    [[noreturn]] static void Format(ValueStack* state, const char* format, ...);
    [[noreturn]] static void __attribute__((naked, noipa)) ArgumentFormat(
        ValueStack* state, const char* format, ...);
    // The native diagnostic entry borrows its caller's message argument cell.
    static void AddLocation(ValueStack* state, const char* volatile* message);
    static void SetObject(int status, Value* destination, ValueStack* state);

private:
    [[noreturn]] static void FormatArgumentCells(volatile unsigned* arguments);
};

}  // namespace nfs::lua
