#include "game/lua/bindings/binding_value_access.h"

namespace nfs::lua {

Value* BindingValueAccess::FindValue(ValueStack* state, int index) {
    if (index <= 0) return state->PseudoIndex(index);

    const auto& fields = *static_cast<const volatile ValueStack*>(state);
    // Index arithmetic is the original unsigned 32-bit address computation.
    const unsigned slot = reinterpret_cast<unsigned>(fields.base) +
                          static_cast<unsigned>(index) * 8u - 8u;
    const unsigned top = reinterpret_cast<unsigned>(fields.top);
    return slot < top ? reinterpret_cast<Value*>(slot) : nullptr;
}

int BindingValueAccess::Truth(ValueStack* state, int index) {
    const Value* const slot = FindValue(state, index);
    if (slot == nullptr) return 0;
    const auto& value = *static_cast<const volatile Value*>(slot);
    const unsigned kind = value.kind;
    if (kind == 0) return 0;
    if (kind == 1 && value.payload == 0) return 0;
    // The native API returns a normalized full word, rather than only AL.
    return 1;
}

void* BindingValueAccess::Object(ValueStack* state, int index) {
    const Value* const slot = FindValue(state, index);
    if (slot == nullptr) return nullptr;
    const auto& value = *static_cast<const volatile Value*>(slot);
    const unsigned kind = value.kind;
    if (kind != 2 && kind != 7) return nullptr;

    unsigned box = value.payload;
    if (kind == 7) box += 0x10u;
    // Test after adding the full-userdata header, including unsigned wrap.
    if (box == 0) return nullptr;
    using PointerWord = unsigned __attribute__((may_alias));
    const unsigned object = *reinterpret_cast<const volatile PointerWord*>(box);
    return reinterpret_cast<void*>(object);
}

} // namespace nfs::lua
