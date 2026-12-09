#include "game/attrib/vaults/gameplay_records.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::race {
void NFS_THISCALL Track_5de4b0(void* record, float value) {
    static_cast<attrib::MilestoneRecord*>(record)->TrackEncoded(
        __builtin_bit_cast(unsigned, value));
}
void NFS_THISCALL Reach_6015b0(void* record, unsigned char reached) {
    static_cast<attrib::MilestoneRecord*>(record)->Reach(reached);
}
void NFS_THISCALL Promote_602a00(void* record) {
    static_cast<attrib::MilestoneRecord*>(record)->Complete();
}
void NFS_THISCALL NotifyTriggered_601730(void* record, unsigned value) {
    static_cast<attrib::SpeedTrapRecord*>(record)->NotifyTriggered(value);
}
void NFS_THISCALL Trigger_602a40(void* record) {
    static_cast<attrib::SpeedTrapRecord*>(record)->Trigger();
}
}

NFS_BIND_CODE(0x005de4b0, nfs::race::Track_5de4b0);
NFS_DIAGNOSTIC_CODE(0x005de4b0, nfs::race::Track_5de4b0);
NFS_BIND_CODE(0x006015b0, nfs::race::Reach_6015b0);
NFS_DIAGNOSTIC_CODE(0x006015b0, nfs::race::Reach_6015b0);
NFS_BIND_CODE(0x00602a00, nfs::race::Promote_602a00);
NFS_DIAGNOSTIC_CODE(0x00602a00, nfs::race::Promote_602a00);
NFS_BIND_CODE(0x00601730, nfs::race::NotifyTriggered_601730);
NFS_DIAGNOSTIC_CODE(0x00601730, nfs::race::NotifyTriggered_601730);
NFS_BIND_CODE(0x00602a40, nfs::race::Trigger_602a40);
NFS_DIAGNOSTIC_CODE(0x00602a40, nfs::race::Trigger_602a40);
