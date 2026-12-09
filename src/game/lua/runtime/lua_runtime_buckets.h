#pragma once

#include "game/lua/runtime/lua_runtime.h"
#include "game/stl/legacy/nodetraits.h"

namespace nfs::lua {

// The Lua free-block map uses the same untagged pool and unsigned key ordering
// as the Node18 entries, with a pointer as its mapped value.
using RuntimeBucketTraits = stl::PoolTraits<RuntimeBucketValue, false>;

}  // namespace nfs::lua
