#pragma once

#include "game/lua/tables/table_storage.h"

namespace nfs::lua {

// Borrowed state/second words. OrderMethod samples second independently for
// its lookup and for the eventual method call, across intervening callbacks.
struct __attribute__((may_alias)) OrderingMethodArguments {
    ValueStack* volatile state;
    void* volatile second;
};
static_assert(offsetof(OrderingMethodArguments, second) == 4);
static_assert(sizeof(OrderingMethodArguments) == 8);

struct __attribute__((may_alias)) OrderingComparisonArguments {
    ValueStack* volatile state;
    const Value* volatile left;
    const Value* volatile right;
};
static_assert(offsetof(OrderingComparisonArguments, left) == 4);
static_assert(offsetof(OrderingComparisonArguments, right) == 8);
static_assert(sizeof(OrderingComparisonArguments) == 12);

struct __attribute__((may_alias)) OrderingStateArgument {
    ValueStack* volatile state;
};
static_assert(sizeof(OrderingStateArgument) == 4);

class ValueOrdering {
public:
    static Value* AgreedMethod(unsigned event, TableStorage* first,
                               const OrderingMethodArguments& arguments);
    static int OrderMethod(unsigned event, const Value* first,
                           const OrderingMethodArguments& arguments);
    static int LessThan(const OrderingComparisonArguments& arguments);
    static int LessEqual(const Value* left, const Value* right,
                         const OrderingStateArgument& argument);
};

}  // namespace nfs::lua
