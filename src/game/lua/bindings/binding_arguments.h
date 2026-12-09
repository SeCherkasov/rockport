#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Zero-based arguments and result slots used by the game's native bindings.
// The interpreter owns the stack; this view retains only its state pointer.
class BindingArguments {
public:
    explicit BindingArguments(ValueStack* state) : state_(state) {}

    void* Function() const;
    void* Object(unsigned index) const;
    void* SimulationObject(unsigned index) const;
    float Number(unsigned index) const;
    int Integer(unsigned index) const;
    unsigned Boolean(unsigned index) const;
    const char* Text(unsigned index) const;
    int ReturnBoolean(unsigned char answer) const;
    int ReturnInteger(int answer) const;
    int ReturnNumber(long double answer) const;

private:
    Value* Argument(unsigned index) const;
    static void* Unbox(const Value* value);
    ValueStack* state_;
};

}  // namespace nfs::lua
