#pragma once

#include "game/lua/tables/table_storage.h"

namespace nfs::lua {

// Raw table operations bypass metamethod dispatch. The address-facing fronts
// borrow the original argument words where lookup can change a later input.
class RawTableOperations final {
public:
    // Consume the top value into an integer reference: slot one is the free
    // list, otherwise reserve beyond the compatibility length (at least two).
    // A nil top is popped and answers -1. Full signed reference reply.
    static int CreateReference(ValueStack* state, int index);
    static Value* __attribute__((naked, noipa)) FindOrInsert(
        ValueStack* state, TableStorage* table, const Value* key);
    static unsigned __attribute__((naked, noipa)) ReplaceTop(ValueStack*, int index);
    static Value* __attribute__((naked, noipa)) PushInteger(ValueStack*, int index, int key);
    static Value* __attribute__((naked, noipa)) SetTopPair(ValueStack*, int index);
    static Value* __attribute__((naked, noipa)) SetInteger(ValueStack*, int index, int key);
    // Move array slot one to key, then publish key in slot one.
    static void __attribute__((naked, noipa)) MoveFirstToIntegerKey(ValueStack*, int index, int key);
    static unsigned __attribute__((naked, noipa)) PushRegistry(ValueStack*, const char* name);

private:
    struct FindArguments;
    struct IndexArguments;
    struct IntegerArguments;
    struct RegistryArguments;
    static Value* __attribute__((noipa)) FindOrInsertIncoming(FindArguments*);
    static unsigned __attribute__((noipa)) ReplaceTopIncoming(IndexArguments*);
    static Value* __attribute__((noipa)) PushIntegerIncoming(IntegerArguments*);
    static Value* __attribute__((noipa)) SetTopPairIncoming(IndexArguments*);
    static Value* __attribute__((noipa)) SetIntegerIncoming(IntegerArguments*);
    static void __attribute__((noipa)) MoveFirstToIntegerKeyIncoming(IntegerArguments*);
    static unsigned __attribute__((noipa)) PushRegistryIncoming(RegistryArguments*);
};

} // namespace nfs::lua
