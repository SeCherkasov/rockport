#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// These views borrow the caller's original cdecl words, rather than copies.
struct __attribute__((may_alias)) ConcatenationRunArguments {
    ValueStack* volatile state;
    int volatile total;
    int volatile last;
};
struct __attribute__((may_alias)) ConcatenationTopArguments {
    ValueStack* volatile state;
    int volatile count;
};
struct __attribute__((may_alias)) ConcatenationErrorArguments {
    ValueStack* volatile state;
    const Value* volatile first;
    const void* volatile second;
};
static_assert(offsetof(ConcatenationRunArguments, total) == 4);
static_assert(offsetof(ConcatenationRunArguments, last) == 8);
static_assert(sizeof(ConcatenationRunArguments) == 12);
static_assert(offsetof(ConcatenationTopArguments, count) == 4);
static_assert(offsetof(ConcatenationErrorArguments, second) == 8);

class ValueConcatenation {
public:
    static void __attribute__((naked, noipa)) Run(ValueStack*, int total, int last);
    static void __attribute__((naked, noipa)) Top(ValueStack*, int count);
    static void __attribute__((naked, noipa)) Error(
        ValueStack*, const Value* first, const Value* second);

private:
    static void FoldArguments(ConcatenationRunArguments&);
    static void TopArguments(ConcatenationTopArguments&);
    static void RewriteError(ConcatenationErrorArguments&);
};

}  // namespace nfs::lua
