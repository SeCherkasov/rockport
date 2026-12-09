#include "game/lua/bindings/message_delivery_context.h"
#include "game/lua/tables/table_storage.h"

namespace nfs::lua {

void MessageDeliveryContext::BuildEmptyTable(ValueStack* state, void*) {
    TableStorage::PushEmpty(state);
}
void MessageDeliveryContext::PushNilArgument() {
    auto& stack = *static_cast<volatile ValueStack*>(state);
    Value* const top = stack.top;
    static_cast<volatile Value*>(top)->kind = 0;
    // The kind store can alias the state prefix. Native60A010 advances the
    // then-current top field, not the pointer held for the preceding store.
    Value* const freshTop = stack.top;
    stack.top = reinterpret_cast<Value*>(reinterpret_cast<unsigned>(freshTop) + sizeof(Value));
}

void MessageDeliveryContext::EnsureTable() {
    if (tableReady != 0) return;
    MessageTableBuilder* const build = builder;
    if (build != nullptr) {
        // Native609FF1/4 holds message first and state second before callback.
        void* const heldMessage = message;
        ValueStack* const heldState = state;
        build(heldState, heldMessage);
    } else {
        PushNilArgument();
    }
    // This is completion publication, not an early reentrancy guard.
    tableReady = 1;
}
} // namespace nfs::lua
