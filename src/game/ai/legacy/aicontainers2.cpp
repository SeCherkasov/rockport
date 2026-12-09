#include "core/hook.h"
#include "core/original.h"

// A byte copy of Allocate_40c760 (ai/aicontainers.cpp) in zMisc.obj,
// registered against it; nothing refers to the copy.

namespace nfs::ai {

// ai/aicontainers.cpp.
void* NFS_STDCALL Allocate_40c760(unsigned count);

}  // namespace nfs::ai

// 0x006558A0, 26 bytes: count * 32 bytes from gFastMem (0x005D29D0 with
// 0x00925B30 in ecx), `ret 0x4`.
NFS_BIND_CODE(0x006558a0, nfs::ai::Allocate_40c760);
NFS_DIAGNOSTIC_CODE(0x006558a0, nfs::ai::Allocate_40c760);
