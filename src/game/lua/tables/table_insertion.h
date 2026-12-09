#pragma once

#include "game/lua/tables/table_storage.h"

namespace nfs::lua {

// Collision placement and the occupied-key distribution used when it fills up.
class TableInsertion final {
public:
    // These fronts retain their original three caller cells across callbacks.
    static Value* __attribute__((naked, noipa)) Insert(
        ValueStack* state, TableStorage* table, const Value* key);
    static Value* __attribute__((naked, noipa)) InsertInteger(
        ValueStack* state, TableStorage* table, int key);
    static int __attribute__((naked, noipa)) Measure(
        TableStorage* table, int* arrayCount, int* hashCount);

private:
    struct Node;
    struct InsertArguments;
    struct MeasureArguments;
    struct IntegerArguments;
    static Value* __attribute__((noipa)) InsertIntegerIncoming(IntegerArguments*);
    static Value* __attribute__((noipa)) InsertIncoming(InsertArguments*);
    static int __attribute__((noipa)) MeasureIncoming(MeasureArguments*);
    static Node* FindMain(TableStorage*, const Value*, unsigned& kind);
    static Node* FindDisplaced(TableStorage*, Node*, Node*& free);
    static Node* MoveCollision(Node*, Node*, Node*);
    static bool ReserveFreeNode(TableStorage*);
    static Value* RebuildAndFind(TableStorage*, Node*, const Value*, InsertArguments*);
    static unsigned IntegerDistance(Node*, MeasureArguments*);
};

}  // namespace nfs::lua
