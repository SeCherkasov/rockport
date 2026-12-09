#pragma once

#include "game/lua/tables/table_storage.h"

namespace nfs::lua {

// NextEntry lends its original three words. The table word becomes the
// integer-to-number source only after the table itself has been retained.
struct __attribute__((may_alias)) TableNextArguments {
    ValueStack* volatile state;
    volatile unsigned tableWord;
    Value* volatile key;
};
static_assert(offsetof(TableNextArguments, tableWord) == 4);
static_assert(offsetof(TableNextArguments, key) == 8);
static_assert(sizeof(TableNextArguments) == 12);

struct __attribute__((may_alias)) TableNextPairArguments {
    ValueStack* volatile state;
    volatile int index;
};
static_assert(offsetof(TableNextPairArguments, index) == 4);
static_assert(sizeof(TableNextPairArguments) == 8);

class TableIteration final {
public:
    // The state word stays borrowed until an invalid-key error is issued.
    // numericScratch also represents the old front's saved ECX word.
    static int __attribute__((noipa)) Position(
        const Value* key, TableStorage* table,
        ValueStack* const volatile& stateCell, volatile unsigned& numericScratch);
    static int __attribute__((noipa)) NextEntry(TableNextArguments& arguments);
    static int __attribute__((noipa)) NextPair(
        const TableNextPairArguments& arguments);
};

}  // namespace nfs::lua
