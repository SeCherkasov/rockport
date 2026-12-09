#pragma once
#include "game/lua/state/value_stack.h"
namespace nfs::lua {
// The second index remains borrowed while the first pseudo-index resolves.
class IndexedComparison {
public:
    static int LessThan(ValueStack*, const volatile int* indices);
};
}  // namespace nfs::lua
