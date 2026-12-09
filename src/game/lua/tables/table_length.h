#pragma once

#include "game/lua/tables/table_storage.h"

namespace nfs::lua {

// Compatibility lengths: an explicit "n" field, the weak registry, then
// consecutive integer keys. The registry table remains on the value stack.
class TableLength final {
public:
    static int __attribute__((naked, noipa)) Get(ValueStack* state, int index);
    static void __attribute__((naked, noipa)) Set(ValueStack* state, int index, int count);
    static void __attribute__((noipa)) EnsureWeakRegistry(ValueStack* state);
    // The legacy register entry and the lookup stages borrow the actual drop word.
    static int __attribute__((noipa)) ReadTopAndDrop(
        ValueStack* state, const volatile int* valuesBelow);

private:
    struct Arguments;
    struct WeakRegistry;
    static int __attribute__((noipa)) GetIncoming(Arguments*);
    static void __attribute__((noipa)) SetIncoming(Arguments*);
    static int NormalizeIndex(ValueStack*, int);
    static Value* Subject(ValueStack*, int);
    static Value* ProbeSubject(ValueStack*, int);
    static Value* FindRegistryEntry(TableStorage*, int arrayCount);
    static Value* PushCountName(ValueStack*);
    static int ReadStoredCount(ValueStack*, Value*, void* table, bool setting, int drop);
    static void StoreOwnCount(ValueStack*, int index, const volatile int* count);
    static void StoreWeakCount(ValueStack*, const Value*, const volatile int* count);
    static Value* ProbeInteger(ValueStack*, void* table, int key);
    static Value* CreateWeakTable(ValueStack*, Value* oldTop, unsigned& copiedKind);
    static WeakRegistry PopulateWeakTable(ValueStack*);
    static Value* InsertRegistryEntry(ValueStack*, TableStorage*);
};

}  // namespace nfs::lua
