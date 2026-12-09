#pragma once

#include "game/sim/registered_interface.h"

namespace nfs::car {

// The registered body interface consists of its COM link and the +8 member
// registered in a body-kind list. Storage is embedded in the physics owner.
class PhysicsBodyInterfaces {
public:
    static void* NFS_THISCALL ConstructSimple(void*, void* registry);
    static void* NFS_THISCALL ConstructRigid(void*, void* registry);
    static void* NFS_THISCALL DestroySimple(void*);
    static void* NFS_THISCALL DestroyRigid(void*);
    static void* NFS_THISCALL DestroySmackable(void*);
    // These entries receive the +8 member, not the whole COM interface.
    static unsigned NFS_THISCALL UnregisterSimple(void* member);
    static unsigned NFS_THISCALL UnregisterRigid(void* member);
    static unsigned NFS_THISCALL UnregisterSmackable(void* member);

    // Runtime-cleanup callbacks intentionally discard the native reply.
    static void NFS_THISCALL ReleaseSimple(void*);
    static void NFS_THISCALL ReleaseRigid(void*);
    static void NFS_THISCALL ReleaseSmackable(void*);

private:
    struct Construction;
    static void RegisterMember(void*);
    static void ReleaseBase(void*);
    static void* Construct(void*, void*, bool simple);
};

}  // namespace nfs::car
