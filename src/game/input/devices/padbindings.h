#pragma once

#include "game/input/bindings/action_binding_runtime.h"
#include "core/original.h"

namespace nfs::input {

// Compatible physical entry for clients not yet using ActionBindingTable.
void NFS_THISCALL ApplyDefaultPadBindings(void* self);

}  // namespace nfs::input
