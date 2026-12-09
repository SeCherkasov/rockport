#include "game/lua/parser/chunk_parser.h"
#include "core/hook.h"

namespace nfs::lua {
void __attribute__((naked, noipa)) Parse_619050(void*, void**) {
    asm volatile("jmp %P0" :: "i"(&ChunkParser::Parse) : "memory");
}
int __attribute__((naked, noipa)) ProtectedParser_6190f0(void*, void*, int) {
    asm volatile("jmp %P0" :: "i"(&ChunkParser::RunProtected) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00619050, nfs::lua::Parse_619050);
NFS_DIAGNOSTIC_CODE(0x00619050, nfs::lua::Parse_619050);
NFS_BIND_CODE(0x006190f0, nfs::lua::ProtectedParser_6190f0);
NFS_DIAGNOSTIC_CODE(0x006190f0, nfs::lua::ProtectedParser_6190f0);
