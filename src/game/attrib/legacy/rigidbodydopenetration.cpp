#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape9 {

// Yes, whatever was asked.
inline unsigned char NFS_STDCALL RigidBody_DoPenetration(void*) {
    return 1;
}

}  // namespace nfs::shape9

namespace {

NFS_BIND_CODE(0x005c75b0, nfs::shape9::RigidBody_DoPenetration);
NFS_DIAGNOSTIC_CODE(0x005c75b0, nfs::shape9::RigidBody_DoPenetration);

}  // namespace
