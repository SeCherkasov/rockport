#include "game/frontend/scripts/fekeytrack.h"
#include "game/frontend/scripts/fescript.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {
unsigned char ScalarIncoming(FEKeyTrack* track, KeyValuePacket* packet) {
    return track->RetargetScalarBorrowed(*packet);
}
unsigned char Vector3Incoming(FEKeyTrack* track, KeyValuePacket* packet) {
    return track->RetargetVector3Borrowed(*packet);
}
unsigned char Vector2Incoming(FEKeyTrack* track, KeyValuePacket* packet) {
    return track->RetargetVector2Borrowed(*packet);
}
unsigned char Words4Incoming(FEKeyTrack* track, KeyValuePacket* packet) {
    return track->RetargetWords4Borrowed(*packet);
}
unsigned char QuaternionIncoming(FEKeyTrack* track, KeyValuePacket* packet) {
    return track->RetargetQuaternionBorrowed(*packet);
}
}

// The sampler can write the scalar time cell and change the late target word.
#define NFS_RETARGET_FRONT(Method, Target, Helper) \
    __attribute__((naked, noipa)) \
    unsigned char NFS_THISCALL FEKeyTrack::Method(FEKeyTrack*, int, Target) { \
        asm volatile("lea 4(%%esp),%%eax\n\t" \
                     "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                     "call %P0\n\t" \
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
                     "ret $8" :: "i"(&Helper) : "memory"); \
    }

NFS_RETARGET_FRONT(RetargetScalar, const unsigned*, ScalarIncoming)
NFS_RETARGET_FRONT(RetargetVector3, const float*, Vector3Incoming)
NFS_RETARGET_FRONT(RetargetVector2, const float*, Vector2Incoming)
NFS_RETARGET_FRONT(RetargetWords4, const unsigned*, Words4Incoming)
NFS_RETARGET_FRONT(RetargetQuaternion, float*, QuaternionIncoming)
#undef NFS_RETARGET_FRONT
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bde80, nfs::frontend::FEKeyTrack::RetargetScalar);
NFS_DIAGNOSTIC_CODE(0x005bde80, nfs::frontend::FEKeyTrack::RetargetScalar);
NFS_BIND_CODE(0x005bdee0, nfs::frontend::FEKeyTrack::RetargetVector3);
NFS_DIAGNOSTIC_CODE(0x005bdee0, nfs::frontend::FEKeyTrack::RetargetVector3);
NFS_BIND_CODE(0x005bdf80, nfs::frontend::FEKeyTrack::RetargetVector2);
NFS_DIAGNOSTIC_CODE(0x005bdf80, nfs::frontend::FEKeyTrack::RetargetVector2);
NFS_BIND_CODE(0x005be000, nfs::frontend::FEKeyTrack::RetargetWords4);
NFS_DIAGNOSTIC_CODE(0x005be000, nfs::frontend::FEKeyTrack::RetargetWords4);
NFS_BIND_CODE(0x005be0a0, nfs::frontend::FEKeyTrack::RetargetQuaternion);
NFS_DIAGNOSTIC_CODE(0x005be0a0, nfs::frontend::FEKeyTrack::RetargetQuaternion);
NFS_BIND_CODE(0x005bf340, nfs::frontend::FEScript::RetargetTrackVector3);
NFS_DIAGNOSTIC_CODE(0x005bf340, nfs::frontend::FEScript::RetargetTrackVector3);
