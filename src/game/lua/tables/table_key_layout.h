#pragma once

#include "game/lua/tables/table_storage.h"

namespace nfs::lua {

// Hash-node placement and the array/hash partition chosen from key counts.
class TableKeyLayout {
public:
    // Exact positive integer keys in the native 24-bit array range, else -1.
    static int __attribute__((noipa)) ArrayIndex(const volatile Value* key);
    static TableNode* __attribute__((noipa)) NumberNode(
        TableStorage* table, const volatile unsigned& numberBits);
    static TableNode* __attribute__((naked, noipa)) MainNode(
        TableStorage* table, const Value* key);
    static int __attribute__((naked, noipa)) ChooseArray(
        const volatile int* bands, int total,
        volatile int* arrayCount, volatile int* hashCount);

private:
    struct MainArguments;
    struct PartitionArguments;
    static TableNode* __attribute__((noipa)) MainNodeArguments(MainArguments*);
    static int __attribute__((noipa)) ChooseArrayArguments(
        const volatile int* bands, PartitionArguments*);
    friend int __attribute__((naked, noipa)) Sizes_607920();
};

}  // namespace nfs::lua
