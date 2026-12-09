#include "game/frontend/scripts/fekeytrack.h"

#include "core/hook.h"

namespace nfs::frontend {
namespace {
void AssignIncoming(FEKeyTrack* track, const FEKeyTrack* volatile* source) {
    track->AssignBorrowed(*source);
}
}

// Source is first loaded from its original formal after reference callbacks.
__attribute__((naked, noipa))
void NFS_THISCALL FEKeyTrack::Assign(FEKeyTrack*, const FEKeyTrack*) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&AssignIncoming) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b95f0, nfs::frontend::FEKeyTrack::Initialize);
NFS_DIAGNOSTIC_CODE(0x005b95f0, nfs::frontend::FEKeyTrack::Initialize);
NFS_BIND_CODE(0x005bcac0, nfs::frontend::FEKeyTrack::Destroy);
NFS_DIAGNOSTIC_CODE(0x005bcac0, nfs::frontend::FEKeyTrack::Destroy);
NFS_BIND_CODE(0x005c1dc0, nfs::frontend::FEKeyTrack::Assign);
NFS_DIAGNOSTIC_CODE(0x005c1dc0, nfs::frontend::FEKeyTrack::Assign);
NFS_BIND_CODE(0x005b3cd0, nfs::frontend::FERefList::Clear);
NFS_DIAGNOSTIC_CODE(0x005b3cd0, nfs::frontend::FERefList::Clear);
