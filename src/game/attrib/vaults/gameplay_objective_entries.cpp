#include "game/attrib/vaults/gameplay_manager.h"
#include "core/hook.h"

namespace nfs::attrib::objective_entries {
#define ENTRY __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
MilestoneRecord* NFS_THISCALL ENTRY Milestone(const GameplayManager* self, unsigned index) {
    return self->GetMilestone(index);
}
SpeedTrapRecord* NFS_THISCALL ENTRY SpeedTrap(const GameplayManager* self, unsigned index) {
    return self->GetSpeedTrap(index);
}
MilestoneRecord* NFS_THISCALL ENTRY NextMilestone(const GameplayManager* self,
        MilestoneRecord* cursor, unsigned char trackingOnly, unsigned bin) {
    return self->NextMilestone(cursor, trackingOnly, bin);
}
SpeedTrapRecord* NFS_THISCALL ENTRY NextSpeedTrap(const GameplayManager* self,
        SpeedTrapRecord* cursor, unsigned char enabledOnly, unsigned bin) {
    return self->NextSpeedTrap(cursor, enabledOnly, bin);
}
MilestoneRecord* NFS_THISCALL ENTRY FirstMilestone(const GameplayManager* self,
        unsigned trackingOnly, unsigned bin) {
    return self->FirstMilestone(static_cast<unsigned char>(trackingOnly), bin);
}
SpeedTrapRecord* NFS_THISCALL ENTRY FirstSpeedTrap(const GameplayManager* self,
        unsigned enabledOnly, unsigned bin) {
    return self->FirstSpeedTrap(static_cast<unsigned char>(enabledOnly), bin);
}
unsigned NFS_THISCALL ENTRY BeginTracking(GameplayManager* self, unsigned bin) {
    return self->BeginMilestoneTracking(bin);
}
unsigned NFS_THISCALL ENTRY EnableTraps(GameplayManager* self, unsigned bin) {
    return self->EnableSpeedTraps(bin);
}
#undef ENTRY
} // namespace nfs::attrib::objective_entries

NFS_BIND_CODE(0x005dda50, nfs::attrib::objective_entries::Milestone);
NFS_DIAGNOSTIC_CODE(0x005dda50, nfs::attrib::objective_entries::Milestone);
NFS_BIND_CODE(0x005ddad0, nfs::attrib::objective_entries::SpeedTrap);
NFS_DIAGNOSTIC_CODE(0x005ddad0, nfs::attrib::objective_entries::SpeedTrap);
NFS_BIND_CODE(0x005dda70, nfs::attrib::objective_entries::NextMilestone);
NFS_DIAGNOSTIC_CODE(0x005dda70, nfs::attrib::objective_entries::NextMilestone);
NFS_BIND_CODE(0x005e4770, nfs::attrib::objective_entries::NextSpeedTrap);
NFS_DIAGNOSTIC_CODE(0x005e4770, nfs::attrib::objective_entries::NextSpeedTrap);
NFS_BIND_CODE(0x005e46d0, nfs::attrib::objective_entries::FirstMilestone);
NFS_DIAGNOSTIC_CODE(0x005e46d0, nfs::attrib::objective_entries::FirstMilestone);
NFS_BIND_CODE(0x005e9d40, nfs::attrib::objective_entries::FirstSpeedTrap);
NFS_DIAGNOSTIC_CODE(0x005e9d40, nfs::attrib::objective_entries::FirstSpeedTrap);
NFS_BIND_CODE(0x005e46f0, nfs::attrib::objective_entries::BeginTracking);
NFS_DIAGNOSTIC_CODE(0x005e46f0, nfs::attrib::objective_entries::BeginTracking);
NFS_BIND_CODE(0x005e9d60, nfs::attrib::objective_entries::EnableTraps);
NFS_DIAGNOSTIC_CODE(0x005e9d60, nfs::attrib::objective_entries::EnableTraps);
