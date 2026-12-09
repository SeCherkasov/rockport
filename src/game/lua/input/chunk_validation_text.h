#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY char luaMainFunctionKind[8] __asm__("luaMainFunctionKind");
extern NFS_COPY_READONLY char luaUnsupportedNumberFormat[28] __asm__("luaUnsupportedNumberFormat");
extern NFS_COPY_READONLY char luaChunkOpcodeSizeName[4] __asm__("luaChunkOpcodeSizeName");

namespace raw {
extern unsigned char luaMainFunctionKind[] __asm__("luaMainFunctionKind");
extern unsigned char luaUnsupportedNumberFormat[] __asm__("luaUnsupportedNumberFormat");
extern unsigned char luaChunkOpcodeSizeName[] __asm__("luaChunkOpcodeSizeName");
}
namespace at {
inline constexpr unsigned luaMainFunctionKind = 0x008a414cu;
inline constexpr unsigned luaUnsupportedNumberFormat = 0x008a456cu;
inline constexpr unsigned luaChunkOpcodeSizeName = 0x008a4590u;
}
}  // namespace nfs::copy
