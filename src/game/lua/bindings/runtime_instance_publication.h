#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// The caller owns this request and may update its fields during callbacks.
struct __attribute__((may_alias)) RuntimeInstanceContext {
    ValueStack* volatile state;
    void* volatile connectionOwner;
    void* volatile keySource;
    unsigned volatile flags;
};
static_assert(sizeof(RuntimeInstanceContext) == 16);
static_assert(offsetof(RuntimeInstanceContext, connectionOwner) == 4);
static_assert(offsetof(RuntimeInstanceContext, keySource) == 8);
static_assert(offsetof(RuntimeInstanceContext, flags) == 12);

class RuntimeInstancePublication final {
public:
    static void __attribute__((naked, noipa)) Publish(RuntimeInstanceContext* context);

private:
    static void __attribute__((noipa)) PublishIncoming(
        RuntimeInstanceContext* context, unsigned volatile* keyCell);
    static void PublishObject(RuntimeInstanceContext& context, void* instance);
};

} // namespace nfs::lua
