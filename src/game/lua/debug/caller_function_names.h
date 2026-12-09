#pragma once

#include "game/lua/memory/thread_storage.h"

namespace nfs::lua {

// Names a call from the caller's CALL/TAILCALL instruction and register origin.
class CallerFunctionNames final {
public:
    static const char* Resolve(CallFrame* frame, const char** name);
    static const char* __attribute__((noipa)) ResolveIncoming(
        CallFrame* frame, const char** const volatile& nameCell);

private:
    static CallFrame* FindCaller(CallFrame* frame);
    static unsigned InstructionIndex(CallFrame* caller, unsigned flags);
    static unsigned ReadInstruction(CallFrame* caller, unsigned index);
};

}  // namespace nfs::lua
