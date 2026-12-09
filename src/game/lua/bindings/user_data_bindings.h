#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// The native global binder reads these original two words after allocation.
struct __attribute__((may_alias)) UserDataGlobalArguments {
    void* volatile object;
    const char* volatile metatable;
};
static_assert(sizeof(UserDataGlobalArguments) == 8);
static_assert(offsetof(UserDataGlobalArguments, metatable) == 4);

class UserDataBindings final {
public:
    static void* __attribute__((noipa)) AllocateAndPush(ValueStack* state, unsigned size);
    static void* __attribute__((naked, noipa)) MatchType(ValueStack*, int, const char*);
    static unsigned ResolveKey(ValueStack* state, int index);
    static unsigned PublishGlobal(ValueStack* state, const char* name,
                                  const UserDataGlobalArguments& arguments);

private:
    struct TypeArguments;
    static void* __attribute__((noipa)) MatchTypeIncoming(TypeArguments* arguments);
    static const char* ReadTypeName(ValueStack* state);
    static void AttachTopMetatable(ValueStack* state);
};

}  // namespace nfs::lua
