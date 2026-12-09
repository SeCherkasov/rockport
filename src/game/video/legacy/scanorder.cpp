#include "core/hook.h"
#include "game/video/vp6/vp6_scan_tables.h"

namespace nfs::video {

// Native cdecl entry 0x00806A31.
void BuildInverse_806a31(void* state) {
    vp6_scan::BuildInverse(state, vp6_scan::alternateCoefficientScan);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00806a31, nfs::video::BuildInverse_806a31);
NFS_DIAGNOSTIC_CODE(0x00806a31, nfs::video::BuildInverse_806a31);
