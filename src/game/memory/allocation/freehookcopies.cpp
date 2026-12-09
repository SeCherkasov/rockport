#include "core/hook.h"
#include "core/original.h"

// A byte copy of the relay to the free hook of EA library unit 14 at
// 0x00909E58, Free_7f78ae (memory/freehook2.cpp), next to which this file
// belongs.

namespace nfs::memory {

// memory/freehook2.cpp.
void Free_7f78ae(void* block);

}  // namespace nfs::memory

// 0x007F84D0: `push ebp; mov ebp,esp; pop ebp; jmp [0x00909E58]`, the same
// ten bytes as 0x007F78AE. The database draws it 21 bytes wide; behind it
// stand two more bodies packed tight: 0x007F84DA, a second copy of the
// same ten bytes, and 0x007F84E4, a lone `ret` that 0x007F9129 pushes as
// the element destructor of its array walk (one byte, too short for our
// jump).
NFS_BIND_CODE(0x007f84d0, nfs::memory::Free_7f78ae);
NFS_DIAGNOSTIC_CODE(0x007f84d0, nfs::memory::Free_7f78ae);
NFS_BIND_CODE(0x007f84da, nfs::memory::Free_7f78ae);
NFS_DIAGNOSTIC_CODE(0x007f84da, nfs::memory::Free_7f78ae);
