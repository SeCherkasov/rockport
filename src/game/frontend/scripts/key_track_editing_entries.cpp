#include "game/frontend/scripts/fekeytrack.h"

#include "core/hook.h"

namespace nfs::frontend {
namespace {
void* DeltaIncoming(FEKeyTrack* track, volatile int* time) {
    return track->LookupDeltaKeyBorrowed(*time);
}

void* InsertIncoming(FEKeyTrack* track, volatile int* time) {
    return track->FindOrCreateKeyBorrowed(*time);
}

unsigned char Vector3Incoming(FEKeyTrack* track, KeyValuePacket* packet) {
    return track->SetVector3Borrowed(*packet);
}

unsigned char Vector2Incoming(FEKeyTrack* track, KeyValuePacket* packet) {
    return track->SetVector2Borrowed(*packet);
}

unsigned char Words4Incoming(FEKeyTrack* track, KeyValuePacket* packet) {
    return track->SetWords4Borrowed(*packet);
}
}

// Each front passes the actual native words, preserving late callback reads.
#define NFS_TRACK_EDIT_FRONT(Return, Method, Signature, Helper, Pop) \
    __attribute__((naked, noipa)) \
    Return NFS_THISCALL FEKeyTrack::Method Signature { \
        asm volatile("lea 4(%%esp),%%eax\n\t" \
                     "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                     "call %P0\n\t" \
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
                     "ret $" #Pop \
                     :: "i"(&Helper) : "memory"); \
    }

NFS_TRACK_EDIT_FRONT(void*, LookupDeltaKey, (FEKeyTrack*, int), DeltaIncoming, 4)
NFS_TRACK_EDIT_FRONT(void*, FindOrCreateKey, (FEKeyTrack*, int), InsertIncoming, 4)
NFS_TRACK_EDIT_FRONT(unsigned char, SetVector3, (FEKeyTrack*, int, const float*),
                     Vector3Incoming, 8)
NFS_TRACK_EDIT_FRONT(unsigned char, SetVector2, (FEKeyTrack*, int, const float*),
                     Vector2Incoming, 8)
NFS_TRACK_EDIT_FRONT(unsigned char, SetWords4, (FEKeyTrack*, int, const unsigned*),
                     Words4Incoming, 8)

#undef NFS_TRACK_EDIT_FRONT
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005aecb0, nfs::frontend::FEKeyTrack::LookupKey);
NFS_DIAGNOSTIC_CODE(0x005aecb0, nfs::frontend::FEKeyTrack::LookupKey);
NFS_BIND_CODE(0x005aed00, nfs::frontend::FEKeyTrack::LookupDeltaKey);
NFS_DIAGNOSTIC_CODE(0x005aed00, nfs::frontend::FEKeyTrack::LookupDeltaKey);
NFS_BIND_CODE(0x005c0830, nfs::frontend::FEKeyTrack::FindOrCreateKey);
NFS_DIAGNOSTIC_CODE(0x005c0830, nfs::frontend::FEKeyTrack::FindOrCreateKey);
NFS_BIND_CODE(0x005c09e0, nfs::frontend::FEKeyTrack::SetVector3);
NFS_DIAGNOSTIC_CODE(0x005c09e0, nfs::frontend::FEKeyTrack::SetVector3);
NFS_BIND_CODE(0x005c0a70, nfs::frontend::FEKeyTrack::SetVector2);
NFS_DIAGNOSTIC_CODE(0x005c0a70, nfs::frontend::FEKeyTrack::SetVector2);
NFS_BIND_CODE(0x005c0ae0, nfs::frontend::FEKeyTrack::SetWords4);
NFS_DIAGNOSTIC_CODE(0x005c0ae0, nfs::frontend::FEKeyTrack::SetWords4);
