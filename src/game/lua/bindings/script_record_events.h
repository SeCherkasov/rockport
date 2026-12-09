#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Resolves an activity's named record and queues its script activation event.
class ScriptRecordEvents final {
public:
    static int __attribute__((noipa, optimize("no-optimize-sibling-calls")))
        Queue(ValueStack* state);
private:
    static int __attribute__((noipa)) QueueFromState(ValueStack* state);
};

} // namespace nfs::lua
