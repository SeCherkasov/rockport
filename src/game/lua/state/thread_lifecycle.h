#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Thread creation shares its parent's registry. Closing any state closes the
// registry's main thread, after retrying the protected finalizer callback.
class ThreadLifecycle {
public:
    static ValueStack* Create(ValueStack* parent);
    // Create a shared-registry thread and publish its tag/pointer at parent.top.
    // Returns the created thread, including the original null result.
    static ValueStack* CreateAndPush(ValueStack* parent);
    static void Close(ValueStack* state);

private:
    static void InitializeFields(ValueStack* thread, ValueStack* parent);
    static void InitializeStacksAndGlobals(ValueStack* thread, ValueStack* parent);
};

}  // namespace nfs::lua
