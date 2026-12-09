#include "game/lua/state/value_stack.h"
#include "game/lua/state/call_frame_storage.h"
#include "game/lua/tables/table_access.h"

namespace nfs::lua {
namespace {
Value* Offset(Value* value, unsigned bytes) {
    return reinterpret_cast<Value*>(reinterpret_cast<unsigned>(value) + bytes);
}
}  // namespace

unsigned ValueStack::PushValue(const Value* value) {
    const auto& source = *static_cast<const volatile Value*>(value);
    const unsigned kind = source.kind;
    auto& state = *static_cast<volatile ValueStack*>(this);
    Value* const top = state.top;
    auto& destination = *static_cast<volatile Value*>(top);
    destination.kind = kind;
    destination.payload = source.payload;

    // Either copied word can alias the stack fields; read capacity afterwards.
    Value* const last = ThreadStorage::Of(this).lastValue;
    const unsigned available = reinterpret_cast<unsigned>(last) -
                               reinterpret_cast<unsigned>(state.top);
    unsigned reply = reinterpret_cast<unsigned>(top);
    if (__builtin_bit_cast(int, available) <= 8) {
        reply = reinterpret_cast<unsigned>(CallFrameStorage::GrowValues(this, 1));
    }
    state.top = Offset(state.top, 8u);
    return reply;
}

Value* ValueStack::StoreTopPair(bool tableOnStack) {
    auto& state = *static_cast<volatile ValueStack*>(this);
    Value* const top = state.top;
    if (tableOnStack) {
        TableAccess::SetEntry(this, Offset(top, 0u - 24u),
                       Offset(top, 0u - 16u), Offset(top, 0u - 8u));
        Value* const after = Offset(state.top, 0u - 24u);
        state.top = after;
        return after;
    }
    TableAccess::SetEntry(this, &globals, Offset(top, 0u - 16u),
                   Offset(top, 0u - 8u));
    Value* const after = Offset(state.top, 0u - 16u);
    state.top = after;
    return after;
}

}  // namespace nfs::lua
