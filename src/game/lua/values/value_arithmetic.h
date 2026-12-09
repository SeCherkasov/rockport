#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Borrow the original two words following the custom-register inputs.
struct __attribute__((may_alias)) ArithmeticArguments {
    Value* volatile right;
    int volatile event;
};
struct __attribute__((may_alias)) ArithmeticErrorArguments {
    ValueStack* volatile state;
    // The parser writes its raw number over this original pointer word.
    unsigned volatile firstWord;
    const Value* volatile second;
};
static_assert(offsetof(ArithmeticArguments, event) == 4);
static_assert(sizeof(ArithmeticArguments) == 8);
static_assert(offsetof(ArithmeticErrorArguments, firstWord) == 4);
static_assert(offsetof(ArithmeticErrorArguments, second) == 8);

class ValueArithmetic {
public:
    static void Execute(Value* left, Value* destination, ValueStack* state,
                        const ArithmeticArguments& arguments);
    static void __attribute__((naked, noipa)) Error(
        ValueStack*, const Value* first, const Value* second);

private:
    static void ErrorArguments(ArithmeticErrorArguments& arguments);
};

}  // namespace nfs::lua
