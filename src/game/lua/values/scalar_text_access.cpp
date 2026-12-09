#include "game/lua/values/scalar_text_conversion.h"
#include "game/lua/strings/interned_string.h"

namespace nfs::lua {

unsigned long long ScalarTextConversion::SelectTextIncoming(ValueStack* state, int index) {
    Value* selected;
    if (index > 0) {
        auto& stack = *static_cast<volatile ValueStack*>(state);
        // Native slot arithmetic wraps in 32 bits before the unsigned top gate.
        const unsigned slotAddress = reinterpret_cast<unsigned>(stack.base)
            + static_cast<unsigned>(index) * sizeof(Value) - sizeof(Value);
        const unsigned topAddress = reinterpret_cast<unsigned>(stack.top);
        if (slotAddress >= topAddress) return 0;
        selected = reinterpret_cast<Value*>(slotAddress);
    } else {
        selected = state->PseudoIndex(index);
    }
    if (selected == nullptr) return 0;

    // The reply keeps the selected cell and the conversion decision together.
    // Conversion itself uses the native outgoing homes in the entry boundary.
    const auto& value = *static_cast<volatile Value*>(selected);
    const unsigned isText = value.kind == 4;
    return static_cast<unsigned long long>(isText) << 32
        | reinterpret_cast<unsigned>(selected);
}

const char* ScalarTextConversion::TextPayload(Value* selected) {
    // Conversion can replace the held cell's payload. Read it only afterward.
    const auto& value = *static_cast<volatile Value*>(selected);
    const unsigned payloadAddress = value.payload;
    return reinterpret_cast<const char*>(payloadAddress + sizeof(InternedString));
}

}  // namespace nfs::lua
