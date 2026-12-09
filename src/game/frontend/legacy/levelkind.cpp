#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"

// A kind-to-level map used by 0x007AEF70 (frontend/lib04helpers.cpp).

namespace nfs::frontend {

// 0x007A4D40, 40 bytes (a jump table of seven words at 0x007A4D68
// follows). Kinds 0, 2, 5 and 6 answer 3; kinds 1, 3 and 4 answer 4; any
// other kind (unsigned above 6) answers -1. The object is not read.
// Thiscall, `ret 0x4`.
int NFS_THISCALL Level_7a4d40Body(void* self, unsigned kind) {
    (void)self;
    switch (kind) {
    case 0:
    case 2:
    case 5:
    case 6:
        return 3;
    case 1:
    case 3:
    case 4:
        return 4;
    default:
        return -1;
    }
}

// The thunk. The caller 0x007AEF70 holds a word in edx across the call and
// subtracts from it afterwards (`sub edx,ebp` at 0x007AEFB6); the original
// never writes edx. See core/preserve.h.
NFS_KEEP_EDX_THISCALL_R(1, int, Level_7a4d40, (void*, unsigned),
                        Level_7a4d40Body)

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a4d40, nfs::frontend::Level_7a4d40);
NFS_DIAGNOSTIC_CODE(0x007a4d40, nfs::frontend::Level_7a4d40);
