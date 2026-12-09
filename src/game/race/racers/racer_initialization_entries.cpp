#include "game/race/racers/racer_info.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::race {
RacerInfo* NFS_THISCALL RacerInfo::ConstructElement(void* self) {
    return RacerInfo::Construct(self);
}
// RacerInfo does not own resources in the array iterator's cleanup phase.
__attribute__((naked, noipa))
void NFS_THISCALL RacerInfo::DestroyElement(void*) {
    asm volatile("ret");
}
void NFS_THISCALL Construct_5e84d0(void* self) {
    static_cast<RacerInfo*>(self)->InitializeIdentity();
}
} // namespace nfs::race

namespace nfs::sweep27 {
void NFS_THISCALL ResetRacer_5e8300(void* self) {
    static_cast<race::RacerInfo*>(self)->ResetForRace();
}
} // namespace nfs::sweep27

NFS_BIND_CODE(0x005eb460, nfs::race::RacerInfo::ConstructElement);
NFS_DIAGNOSTIC_CODE(0x005eb460, nfs::race::RacerInfo::ConstructElement);
NFS_BIND_CODE(0x005e84d0, nfs::race::Construct_5e84d0);
NFS_DIAGNOSTIC_CODE(0x005e84d0, nfs::race::Construct_5e84d0);
NFS_BIND_CODE(0x005e8300, nfs::sweep27::ResetRacer_5e8300);
NFS_DIAGNOSTIC_CODE(0x005e8300, nfs::sweep27::ResetRacer_5e8300);
NFS_BIND_CODE(0x005e3010, nfs::race::RacerInfo::DestroyElement);
NFS_DIAGNOSTIC_CODE(0x005e3010, nfs::race::RacerInfo::DestroyElement);
