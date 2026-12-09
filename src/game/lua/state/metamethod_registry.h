#pragma once

#include "game/lua/tables/table_storage.h"

namespace nfs::lua {
struct InternedString;
class MetamethodRegistry {
public:
    static InternedString* InitializeEventNames(ValueStack* state);
    static Value* __attribute__((naked, noipa)) LookupCached(
        TableStorage* table, int event, const InternedString* name);
};
}  // namespace nfs::lua
