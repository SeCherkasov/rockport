#include "game/attrib/vaults/gameplay_records.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {

void NFS_THISCALL FillMilestone_5ee250(void* record) {
    static_cast<MilestoneRecord*>(record)->LoadAttributes();
}

void NFS_THISCALL ReadThreeAttributes_5e5890(void* record) {
    static_cast<SpeedTrapRecord*>(record)->LoadAttributes();
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005ee250, nfs::attrib::FillMilestone_5ee250);
NFS_DIAGNOSTIC_CODE(0x005ee250, nfs::attrib::FillMilestone_5ee250);
NFS_BIND_CODE(0x005e5890, nfs::attrib::ReadThreeAttributes_5e5890);
NFS_DIAGNOSTIC_CODE(0x005e5890, nfs::attrib::ReadThreeAttributes_5e5890);
