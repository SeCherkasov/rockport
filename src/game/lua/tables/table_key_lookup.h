#pragma once

#include "game/lua/tables/table_storage.h"

namespace nfs::lua {
struct InternedString;

// Raw value lookup; a missing key returns the shared nil cell, never null.
class TableKeyLookup final {
public:
    // Any key: exact integers and interned strings select their owned paths.
    // The native entry borrows and may overwrite its original second word.
    static Value* __attribute__((naked, noipa)) Lookup(TableStorage*, const Value*);
    static Value* Find(TableStorage* table, const Value* key);
    static Value* FindString(TableStorage* table, const InternedString* key);
    // The numeric hash path reuses the caller's original key cell as F32.
    static Value* __attribute__((naked, noipa)) FindInteger(TableStorage*, int);

private:
    struct LookupIncoming;
    static unsigned long long __attribute__((noipa, force_align_arg_pointer))
        DispatchIncoming(LookupIncoming*, const Value* heldKey);
    struct IntegerArguments;
    static Value* __attribute__((noipa)) FindIntegerIncoming(IntegerArguments*);
};

}  // namespace nfs::lua
