#include "core/hook.h"
#include "core/original.h"

// A fixed-size reserve front, next to stl/vectorreserve.cpp.

namespace nfs::stl {

// 0x00781570, 8 bytes. Reserves 8 elements: `push 8; call 0x0077FCF0`
// (the vector's reserve, thiscall, one stack word, `ret 4`) on the same
// ecx, which is never touched. thiscall, no stack words, `ret`.
using Reserve781570Fn = void NFS_THISCALL(void* self, unsigned count);

void NFS_THISCALL ReserveEight_781570(void* self) {
    ::nfs::CodeAt<Reserve781570Fn>(0x0077fcf0u)(self, 8);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00781570, nfs::stl::ReserveEight_781570);
NFS_DIAGNOSTIC_CODE(0x00781570, nfs::stl::ReserveEight_781570);
