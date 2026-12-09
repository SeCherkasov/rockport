#pragma once

#include "game/lua/tables/table_storage.h"

namespace nfs::lua {

// These views borrow the original caller's words across error/lookup calls.
struct __attribute__((may_alias)) TableReadArguments {
    ValueStack* volatile state;
    const Value* volatile object;
    const Value* volatile key;
    volatile int depth;
};
static_assert(offsetof(TableReadArguments, object) == 4);
static_assert(offsetof(TableReadArguments, key) == 8);
static_assert(offsetof(TableReadArguments, depth) == 12);
static_assert(sizeof(TableReadArguments) == 16);

struct __attribute__((may_alias)) NonTableReadArguments {
    const Value* volatile key;
    volatile int depth;
};
static_assert(offsetof(NonTableReadArguments, depth) == 4);
static_assert(sizeof(NonTableReadArguments) == 8);

struct __attribute__((may_alias)) TableWriteArguments {
    ValueStack* volatile state;
    // Set holds the initial object before reusing its actual cell for FTOL.
    volatile unsigned objectWord;
    const Value* volatile key;
    const Value* volatile value;
};
static_assert(offsetof(TableWriteArguments, objectWord) == 4);
static_assert(offsetof(TableWriteArguments, key) == 8);
static_assert(offsetof(TableWriteArguments, value) == 12);
static_assert(sizeof(TableWriteArguments) == 16);

class TableAccess final {
public:
    static const Value* __attribute__((noipa)) Get(
        const TableReadArguments& arguments);
    static const Value* __attribute__((noipa)) GetNonTable(
        ValueStack* state, const Value* object,
        const NonTableReadArguments& arguments);
    static const Value* __attribute__((noipa)) GetTableIndex(
        const TableReadArguments& arguments);
    static void __attribute__((noipa)) Set(TableWriteArguments& arguments);
    // Cdecl entry: Set borrows and may reuse the actual four stack words.
    static void SetEntry(ValueStack* state, const Value* object,
                         const Value* key, const Value* value);
};

}  // namespace nfs::lua
