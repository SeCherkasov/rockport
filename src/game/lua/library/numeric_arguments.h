#pragma once

namespace nfs::lua {
struct ValueStack;

// Numeric argument coercion and nil/missing defaults for Lua library calls.
class NumericArguments {
public:
    static float Check(ValueStack* state, int index);
    static float __attribute__((naked, noipa)) Optional(ValueStack* state, int index,
                                                       float fallback);
private:
    static float OptionalIncoming(volatile unsigned* arguments);
};
}  // namespace nfs::lua
