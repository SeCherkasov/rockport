#pragma once

#include "game/lua/tables/table_storage.h"

namespace nfs::lua {

// The original Resize entry keeps these three caller cells live across calls.
struct __attribute__((may_alias)) TableResizeArguments {
    ValueStack* volatile state;
    TableStorage* volatile table;
    volatile int hashExponent;
};
static_assert(offsetof(TableResizeArguments, state) == 0);
static_assert(offsetof(TableResizeArguments, table) == 4);
static_assert(offsetof(TableResizeArguments, hashExponent) == 8);
static_assert(sizeof(TableResizeArguments) == 12);

class TableResizing final {
public:
    // Measure first; the original state cell remains late until resize begins.
    static void Rehash(TableStorage* table, ValueStack* const volatile& stateCell);
    static void __attribute__((noipa)) Resize(
        int arraySize, const TableResizeArguments& arguments);
    // Raw entry: EAX supplies arraySize in addition to these stack words.
    static void ResizeEntry(ValueStack* state, TableStorage* table, int hashExponent);
    static void __attribute__((noipa)) ResizeArray(
        TableStorage* table, int size, ValueStack* const volatile& stateCell);
    static void __attribute__((noipa)) RebuildNodes(
        ValueStack* state, TableStorage* table, const volatile int& exponentCell);
};

} // namespace nfs::lua
