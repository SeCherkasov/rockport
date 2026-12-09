#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/render/original_data/objects.h"

namespace nfs::shape9 {

// Whether the global holds anything.
template <auto Global>
unsigned char GlobalIsSet() {
    return *reinterpret_cast<void**>(Global.Address()) != nullptr ? 1 : 0;
}

}  // namespace nfs::shape9

namespace {

NFS_BIND_CODE(0x006c2990, nfs::shape9::GlobalIsSet<NFS_COPY_LOCATION(data_009017D0)>);
NFS_DIAGNOSTIC_CODE(0x006c2990, nfs::shape9::GlobalIsSet<NFS_COPY_LOCATION(data_009017D0)>);
NFS_BIND_CODE(0x006c2a90, nfs::shape9::GlobalIsSet<NFS_COPY_LOCATION(bss_0093E7BC)>);
NFS_DIAGNOSTIC_CODE(0x006c2a90, nfs::shape9::GlobalIsSet<NFS_COPY_LOCATION(bss_0093E7BC)>);

}  // namespace
