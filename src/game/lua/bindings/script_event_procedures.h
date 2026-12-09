#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {
// Resolve a named event procedure and publish its closure in the globals table.
class ScriptEventProcedures final {
public:
    static int BindTopName(ValueStack* state);
private:
    static const char* ReadName(ValueStack* state);
    static void Publish(ValueStack* state, void* procedure);
};
}  // namespace nfs::lua
