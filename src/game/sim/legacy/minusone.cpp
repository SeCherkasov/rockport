#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// MinusOne, zSim.obj.

namespace nfs::sim {
// ---------------------------------------------------------------------------
// 0x006F9300 and 0x006F9370, 4 bytes each; slots 11 and 13 of 0x008B0C80.
// thiscall, bare `ret`: -1.
int NFS_THISCALL MinusOne_6f9300(void*) {
    return -1;
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006f9300, nfs::sim::MinusOne_6f9300);
NFS_DIAGNOSTIC_CODE(0x006f9300, nfs::sim::MinusOne_6f9300);
NFS_BIND_CODE(0x006f9370, nfs::sim::MinusOne_6f9300);
NFS_DIAGNOSTIC_CODE(0x006f9370, nfs::sim::MinusOne_6f9300);
