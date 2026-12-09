#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Borrowed original cdecl packet; the second index is sampled after resolving
// the first one, which can call PseudoIndex.
struct __attribute__((may_alias)) IndexedComparisonArguments {
    ValueStack* volatile state;
    volatile int first;
    volatile int second;
};
static_assert(offsetof(IndexedComparisonArguments, first) == 4);
static_assert(offsetof(IndexedComparisonArguments, second) == 8);
static_assert(sizeof(IndexedComparisonArguments) == 12);

// Equal may call a metamethod before sampling the original right operand
// again. Keep that caller-owned cell separate from the held left value.
struct __attribute__((may_alias)) ValueEqualityArguments {
    ValueStack* volatile state;
    const Value* volatile left;
    const Value* volatile right;
};
static_assert(offsetof(ValueEqualityArguments, left) == 4);
static_assert(offsetof(ValueEqualityArguments, right) == 8);
static_assert(sizeof(ValueEqualityArguments) == 12);

class ValueComparison {
public:
    static int IndexedRawEqual(const IndexedComparisonArguments& arguments);
    static int IndexedEqual(const IndexedComparisonArguments& arguments);
    static int RuntimeInstanceEqual(ValueStack* state);
    static int Equal(const ValueEqualityArguments& arguments);
};

}  // namespace nfs::lua
