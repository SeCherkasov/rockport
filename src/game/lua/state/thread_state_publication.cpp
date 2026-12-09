#include "game/lua/state/thread_lifecycle.h"

namespace nfs::lua {
__attribute__((noipa)) ValueStack* ThreadLifecycle::CreateAndPush(ValueStack* parent) {
    // Native614CE0 holds the incoming parent in ESI through Create; a callback
    // must not turn this input into a reload from the caller's argument home.
    asm volatile("" : "+r"(parent) : : "memory");
    ValueStack* const made = Create(parent);
    auto& state = *static_cast<volatile ValueStack*>(parent);
    auto* const top = static_cast<volatile Value*>(state.top);
    top->kind = 8u;
    top->payload = reinterpret_cast<unsigned>(made);
    // Either published word may alias state.top. Read it again after both
    // stores, then preserve the native wrapped byte advance.
    state.top = reinterpret_cast<Value*>(reinterpret_cast<unsigned>(state.top) + 8u);
    return made;
}
}  // namespace nfs::lua
