#pragma once

#include "game/lua/memory/thread_storage.h"

namespace nfs::lua {

// Growth of the two arrays behind an already initialized interpreter state.
// ThreadStorage continues to own their initialization and release.
class CallFrameStorage {
public:
    static ValueStack* RebaseValues(ValueStack* state, Value* oldStack);
    static ValueStack* ResizeValues(ValueStack* state, int count);
    static CallFrame* ResizeFrames(ValueStack* state, int count);
    static ValueStack* GrowValues(ValueStack* state, int extra);

    // Admission and growth policy for the two interpreter stacks.
    static int EnsureValueRoom(ValueStack* state, int extra);
    static void GrowFrames(ValueStack* state);
};

}  // namespace nfs::lua
