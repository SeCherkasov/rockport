#include "game/frontend/engine/fengine.h"
#include "game/frontend/engine/package_pointer_events.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
namespace {
void UpdateIncoming(FEngine* engine, PackagePointerPacket* packet) {
    engine->UpdatePackagePointerStateBorrowed(*packet);
}
}  // namespace

// Native 0x005B0940 publishes F32 coordinates to S+12/S+16, then AL to S+16.
// Public typed callers and the raw registration share these actual four words.
__attribute__((naked, noipa))
void NFS_THISCALL FEngine::UpdatePackagePointerState(FEngine*, FEPackage*,
                                                   PackageMouseState*, float, float) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 :: "i"(&UpdateIncoming) : "memory");
}

void NFS_THISCALL DispatchPackagePointerEvents(FEngine* engine, FEPackage* package) {
    engine->DispatchPackagePointerEvents(package);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b0940, nfs::frontend::FEngine::UpdatePackagePointerState);
NFS_DIAGNOSTIC_CODE(0x005b0940, nfs::frontend::FEngine::UpdatePackagePointerState);
NFS_BIND_CODE(0x005b0b20, nfs::frontend::DispatchPackagePointerEvents);
NFS_DIAGNOSTIC_CODE(0x005b0b20, nfs::frontend::DispatchPackagePointerEvents);
