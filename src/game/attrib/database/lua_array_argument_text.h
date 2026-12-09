#pragma once

namespace nfs::attrib {

using LuaArrayArgumentText = char[28];

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const LuaArrayArgumentText luaArrayArgumentTypeError __asm__("luaArrayArgumentTypeError");
#endif

inline const char* LuaArrayArgumentTypeError() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return luaArrayArgumentTypeError;
#else
    return reinterpret_cast<const char*>(0x008a47f8u);
#endif
}

}  // namespace nfs::attrib
