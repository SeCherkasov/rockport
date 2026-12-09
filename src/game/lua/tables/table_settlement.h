#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Settles both cells of each table entry, recursively including nested tables.
class TableSettlement {
public:
    static Value* __attribute__((naked, noipa)) Apply(ValueStack* state);

private:
    struct Arguments;
    TableSettlement(ValueStack*, Arguments*);
    static Value* __attribute__((noipa)) ApplyIncoming(Arguments*);
    Value* Walk();
    void SettlePair();
    void SettleNumber(int index);
    void SettleUserData(int index);
    void Recurse();
    static Value* PushMetatable(ValueStack*, int);
    static Value* ResolveMetadata(ValueStack*, Value*);

    ValueStack* const state_;
    Arguments* const incoming_;
};

}  // namespace nfs::lua
