#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

class ScalarTextConversion {
public:
    // Parse borrows its original text cell as the CRT end-pointer destination.
    static int __attribute__((naked, noipa)) ParseNumber(const char* text, float* result);
    // Only numeric values change; the text tag precedes interning its payload.
    static int __attribute__((naked, noipa)) ConvertNumber(ValueStack* state, Value* value);
    // Borrow the text payload after resolving and, when needed, converting the value.
    static const char* __attribute__((naked, noipa)) Text(ValueStack* state, int index);
    static unsigned __attribute__((noipa)) TextLength(ValueStack* state, int index);

private:
    static unsigned long long __attribute__((noipa, force_align_arg_pointer))
        SelectTextIncoming(ValueStack* state, int index);
    static const char* __attribute__((noipa, force_align_arg_pointer))
        TextPayload(Value* value);
    struct ParsePacket;
    struct ConversionPacket;
    static int ParseIncoming(volatile ParsePacket* arguments);
    static int ConvertIncoming(volatile ConversionPacket* arguments);
};

}  // namespace nfs::lua
