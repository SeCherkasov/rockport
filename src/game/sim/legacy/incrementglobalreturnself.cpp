#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/sim/original_data/objects.h"

namespace nfs::shape9 {

// One less in the counter.
template <auto Global>
void DecrementGlobal() {
    --*reinterpret_cast<unsigned*>(Global.Address());
}

// One more in the counter; the object comes back untouched.
template <auto Global>
void* NFS_THISCALL IncrementGlobalReturnSelf(void* self) {
    ++*reinterpret_cast<unsigned*>(Global.Address());
    return self;
}

}  // namespace nfs::shape9

namespace {

NFS_BIND_CODE(0x006eb890, nfs::shape9::IncrementGlobalReturnSelf<NFS_COPY_LOCATION(bss_00988EC8)>);
NFS_DIAGNOSTIC_CODE(0x006eb890, nfs::shape9::IncrementGlobalReturnSelf<NFS_COPY_LOCATION(bss_00988EC8)>);
NFS_BIND_CODE(0x006eb8a0, nfs::shape9::DecrementGlobal<NFS_COPY_LOCATION(bss_00988EC8)>);
NFS_DIAGNOSTIC_CODE(0x006eb8a0, nfs::shape9::DecrementGlobal<NFS_COPY_LOCATION(bss_00988EC8)>);

}  // namespace
