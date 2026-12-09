#include "core/hook.h"
#include "core/original.h"

// Operation kernels of the protection interpreter (the kOp column of
// protect/ops.cpp): leaves that combine two words and answer one.

namespace nfs::protect {

// 0x007A82B0, 18 bytes. The kOp of P_7c3010 (protect/ops.cpp): signed
// `first < second` (`cmp ecx,edx; setl al` over a cleared eax), answered
// as a full word 0/1. stdcall, two words, `ret 0x8`.
int NFS_STDCALL Less_7a82b0(int first, int second) {
    return first < second ? 1 : 0;
}

}  // namespace nfs::protect

NFS_BIND_CODE(0x007a82b0, nfs::protect::Less_7a82b0);
NFS_DIAGNOSTIC_CODE(0x007a82b0, nfs::protect::Less_7a82b0);
