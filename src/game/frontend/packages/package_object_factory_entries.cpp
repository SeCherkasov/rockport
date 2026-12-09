#include "game/frontend/packages/package_reader.h"
#include "core/hook.h"

namespace nfs::frontend {

// Copy the native held kind before callbacks, leaving the caller's word intact.
__attribute__((naked, noipa))
FEObject* NFS_THISCALL PackageReader::CreateObject(PackageReader*, unsigned) {
    asm volatile("push 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4" :: "i"(&CreateKindHeld) : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bee70, nfs::frontend::PackageReader::CreateObject);
NFS_DIAGNOSTIC_CODE(0x005bee70, nfs::frontend::PackageReader::CreateObject);
