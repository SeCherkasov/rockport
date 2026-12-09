#include "core/hook.h"
#include "core/original.h"

namespace nfs::race {

// 0x005DBED0. The records start at +0x18 and are 0x194 bytes each; the
// original's imul is signed but a wrapped product lands on the same bits.
void* NFS_THISCALL RecordAt_5dbed0(void* self, unsigned index) {
    return reinterpret_cast<char*>(self) + 0x18u + index * 0x194u;
}

}  // namespace nfs::race

  // bare-jmp twin
NFS_BIND_CODE(0x005dbed0, nfs::race::RecordAt_5dbed0);
NFS_DIAGNOSTIC_CODE(0x005dbed0, nfs::race::RecordAt_5dbed0);
