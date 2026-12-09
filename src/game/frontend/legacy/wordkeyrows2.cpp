#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Belongs next to frontend/wordkeyrows.cpp: the linear counterpart of the
// halving search at 0x007E88F0, placed right after it in the image, over a
// table of four-byte records whose first sixteen bits are the key.

namespace nfs::frontend {
namespace {

// 0x007E8980, 29 bytes. Walk `count` four-byte records from `table` and
// answer the first whose low word (movzx at 0x007E8987) equals `key` compared
// on the full 32 bits (cmp edi,esi at 0x007E898B), else null. The count is
// tested signed (jle at 0x007E8985, jl at 0x007E8992). Register arguments:
// ecx = table, esi = key, edx = count, nothing on the stack; bare `ret`,
// answer in eax; edi is saved by the original.
void* FindBody_7e8980(const unsigned char* table, unsigned key, int count) {
    for (int i = 0; i < count; ++i) {
        const unsigned short word =
            *reinterpret_cast<const unsigned short*>(table + i * 4);
        if (word == key)
            return const_cast<unsigned char*>(table + i * 4);
    }
    return nullptr;
}

}  // namespace

NFS_TAKE_ECX_ESI_EDX_CDECL_R(0, void*, Find_7e8980,
                             ([[maybe_unused]] const unsigned char* table,
                              [[maybe_unused]] unsigned key,
                              [[maybe_unused]] int count),
                             FindBody_7e8980)

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007e8980, nfs::frontend::Find_7e8980);
NFS_DIAGNOSTIC_CODE(0x007e8980, nfs::frontend::Find_7e8980);
