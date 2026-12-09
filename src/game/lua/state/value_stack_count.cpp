#include "game/lua/state/value_stack.h"
#include "core/hook.h"

namespace nfs::lua {

int ValueStack::Count(const ValueStack* state) {
    const auto& stack = *static_cast<const volatile ValueStack*>(state);
    // Read top before base, as in the interpreter's native count operation.
    const unsigned topAddress = reinterpret_cast<unsigned>(stack.top);
    const unsigned baseAddress = reinterpret_cast<unsigned>(stack.base);
    const unsigned byteSpan = topAddress - baseAddress;
    // Subtraction wraps before interpreting the sign. Arithmetic right shift
    // also preserves native floor behavior for negative, non-aligned spans.
    return __builtin_bit_cast(int, byteSpan) >> 3;
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x00605a50, nfs::lua::ValueStack::Count);
NFS_DIAGNOSTIC_CODE(0x00605a50, nfs::lua::ValueStack::Count);
