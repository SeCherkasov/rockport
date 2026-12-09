#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_milestone_state.h"

namespace nfs::race {

void NFS_THISCALL NotifyPursuitStarted_5edd10(void* self) {
    static_cast<attrib::GameplayManager*>(self)->NotifyPursuitStarted();
}

void NFS_THISCALL LoadMilestoneInfo_5f6430(void* self, const unsigned* records,
                                         unsigned count) {
    static_cast<attrib::GameplayManager*>(self)->LoadMilestoneInfo(
        reinterpret_cast<const attrib::SavedMilestoneState*>(records), count);
}

int NFS_THISCALL CopyAll_5edcb0(void* self, unsigned* out) {
    return static_cast<int>(static_cast<const attrib::GameplayManager*>(self)
        ->SaveMilestoneInfo(reinterpret_cast<attrib::SavedMilestoneState*>(out)));
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005edd10, nfs::race::NotifyPursuitStarted_5edd10);
NFS_DIAGNOSTIC_CODE(0x005edd10, nfs::race::NotifyPursuitStarted_5edd10);
NFS_BIND_CODE(0x005f6430, nfs::race::LoadMilestoneInfo_5f6430);
NFS_DIAGNOSTIC_CODE(0x005f6430, nfs::race::LoadMilestoneInfo_5f6430);
NFS_BIND_CODE(0x005edcb0, nfs::race::CopyAll_5edcb0);
NFS_DIAGNOSTIC_CODE(0x005edcb0, nfs::race::CopyAll_5edcb0);
