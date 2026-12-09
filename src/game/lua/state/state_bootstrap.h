#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

struct BootstrapStorage;

// Builds the shared storage and initial objects of a newly allocated state.
// Initialize is the two-word callback used by ProtectedCalls::Run.
class StateBootstrap {
public:
    static void __attribute__((naked, noipa)) Initialize(ValueStack* state, void* data);
    static unsigned DefaultPanic(ValueStack* state);

private:
    StateBootstrap(ValueStack* state, BootstrapStorage* storage)
        : state_(state), storage_(storage) {}
    static void InitializeIncoming(volatile unsigned* arguments);
    void PublishStorage();
    void BuildInitialObjects();

    ValueStack* state_;
    BootstrapStorage* storage_;
};

}  // namespace nfs::lua
