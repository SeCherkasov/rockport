#include "core/hook.h"
#include "core/original.h"

// Unreferenced leaf of zAI.obj.

namespace nfs::ai {

// 0x0040B450, 5 bytes. Hands its float argument back on st(0) (`fld`, no
// arithmetic). Cdecl, `ret`.
float Pass_40b450(float value) {
    return value;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x0040b450, nfs::ai::Pass_40b450);
NFS_DIAGNOSTIC_CODE(0x0040b450, nfs::ai::Pass_40b450);
