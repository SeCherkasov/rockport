#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::lua {

struct LuaRuntime;

// The interpreter's native memory callbacks read the live pointer at +0.
struct LuaRuntimePublication {
    LuaRuntime* volatile current;
    std::uint32_t reserved;
};
static_assert(sizeof(LuaRuntimePublication) == 0x08);
static_assert(offsetof(LuaRuntimePublication, current) == 0x00);
static_assert(offsetof(LuaRuntimePublication, reserved) == 0x04);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern LuaRuntimePublication luaRuntimePublication __asm__("luaRuntimePublication");
#endif

inline LuaRuntime* volatile& CurrentLuaRuntimeStorage() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return luaRuntimePublication.current;
#else
    return *reinterpret_cast<LuaRuntime* volatile*>(0x0091e0c8u);
#endif
}

}  // namespace nfs::lua
