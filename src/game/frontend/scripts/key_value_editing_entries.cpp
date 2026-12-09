#include "game/frontend/scripts/fekeytrack.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {
unsigned char ScalarIncoming(FEKeyTrack* track, KeyValuePacket* packet) {
    return track->SetScalarBorrowed(*packet);
}
unsigned char QuaternionIncoming(FEKeyTrack* track, KeyValuePacket* packet) {
    return track->SetQuaternionBorrowed(*packet);
}
unsigned char MaterializeIncoming(FEKeyTrack* track, volatile int* time) {
    return track->MaterializeKeyBorrowed(*time);
}
}  // namespace

// Setters read the actual value word after key lookup/allocation; Materialize
// also exposes its original time home as the native scalar output scratch.
#define NFS_KEY_VALUE_FRONT(Method, Signature, Helper, Pop) \
    __attribute__((naked, noipa)) \
    unsigned char NFS_THISCALL FEKeyTrack::Method Signature { \
        asm volatile("lea 4(%%esp),%%eax\n\t" \
                     "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                     "call %P0\n\t" \
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
                     "ret $" #Pop \
                     :: "i"(&Helper) : "memory"); \
    }

NFS_KEY_VALUE_FRONT(SetScalar, (FEKeyTrack*, int, const unsigned*), ScalarIncoming, 8)
NFS_KEY_VALUE_FRONT(SetQuaternion, (FEKeyTrack*, int, const float*), QuaternionIncoming, 8)
NFS_KEY_VALUE_FRONT(MaterializeKey, (FEKeyTrack*, int), MaterializeIncoming, 4)

#undef NFS_KEY_VALUE_FRONT
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005c0980, nfs::frontend::FEKeyTrack::SetScalar);
NFS_DIAGNOSTIC_CODE(0x005c0980, nfs::frontend::FEKeyTrack::SetScalar);
NFS_BIND_CODE(0x005c0b70, nfs::frontend::FEKeyTrack::SetQuaternion);
NFS_DIAGNOSTIC_CODE(0x005c0b70, nfs::frontend::FEKeyTrack::SetQuaternion);
NFS_BIND_CODE(0x005c1f20, nfs::frontend::FEKeyTrack::MaterializeKey);
NFS_DIAGNOSTIC_CODE(0x005c1f20, nfs::frontend::FEKeyTrack::MaterializeKey);
