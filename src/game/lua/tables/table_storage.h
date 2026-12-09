#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

struct TableNode;

// Allocation-facing table storage. Resizing and collection retain ownership
// of the arrays after construction.
struct __attribute__((may_alias)) TableStorage {
    unsigned char unk_00[6];
    unsigned char volatile cacheFlags;
    unsigned char volatile hashExponent;
    TableStorage* volatile metatable;
    Value* volatile array;
    TableNode* volatile nodes;
    TableNode* volatile freeNode;
    unsigned char unk_18[4];
    unsigned volatile arrayCount;

    static TableStorage* Create(ValueStack* state, int arraySize, int hashSize);
    static void* PushEmpty(ValueStack* state);
};
static_assert(offsetof(TableStorage, cacheFlags) == 6);
static_assert(offsetof(TableStorage, hashExponent) == 7);
static_assert(offsetof(TableStorage, metatable) == 8);
static_assert(offsetof(TableStorage, array) == 0x0c);
static_assert(offsetof(TableStorage, nodes) == 0x10);
static_assert(offsetof(TableStorage, freeNode) == 0x14);
static_assert(offsetof(TableStorage, arrayCount) == 0x1c);
static_assert(sizeof(TableStorage) == 0x20);

}  // namespace nfs::lua
