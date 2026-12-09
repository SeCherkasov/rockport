#pragma once

#include "core/original.h"
#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// State initialization and the process-wide collector's KiB control interface.
class StateControl {
public:
    static unsigned CollectionThreshold(ValueStack* state);
    static unsigned AllocatedKilobytes(ValueStack* state);
    static void SetCollectionThreshold(ValueStack* state, unsigned kilobytes);
    static ValueStack* NFS_REGPARM3 Reset(ValueStack* state);
};

}  // namespace nfs::lua
