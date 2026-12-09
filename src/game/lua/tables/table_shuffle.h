#pragma once

#include "game/lua/tables/table_storage.h"

namespace nfs::lua {

// Script-visible repeated random swaps through the interpreter value stack.
class TableShuffle final {
public:
    static int Run(ValueStack* state);

private:
    struct Exchange;
    static void Swap(ValueStack*, unsigned& first, unsigned drawn);
    static Value* PushPairAndFindFirst(Exchange*);
    static Value* FindSecond(Exchange*, TableStorage*, Value* after);
    static Value* CreateIntegerSlot(Exchange*, int key, Value* keyCell);
};

}  // namespace nfs::lua
