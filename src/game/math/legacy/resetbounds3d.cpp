#if defined(__x86_64__)
#include "core/field.h"
namespace nfs::math {
void ResetBounds3D_45fb70(void* least, void* greatest) {
    ::nfs::StoreWord(least, 0, 0x7f7fffffu);
    ::nfs::StoreWord(least, 4, 0x7f7fffffu);
    ::nfs::StoreWord(least, 8, 0x7f7fffffu);
    ::nfs::StoreWord(greatest, 0, 0xff7fffffu);
    ::nfs::StoreWord(greatest, 4, 0xff7fffffu);
    ::nfs::StoreWord(greatest, 8, 0xff7fffffu);
}
}
#else
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// ResetBounds3D, zBWare.obj.

namespace nfs::math {
// 0x0045FB70.
void ResetBounds3D_45fb70(void* least, void* greatest) {
    ::nfs::StoreWord(least, 0x0, 0x7f7fffffu);
    ::nfs::StoreWord(least, 0x4, 0x7f7fffffu);
    ::nfs::StoreWord(least, 0x8, 0x7f7fffffu);
    ::nfs::StoreWord(greatest, 0x0, 0xff7fffffu);
    ::nfs::StoreWord(greatest, 0x4, 0xff7fffffu);
    ::nfs::StoreWord(greatest, 0x8, 0xff7fffffu);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0045fb70, nfs::math::ResetBounds3D_45fb70);
NFS_DIAGNOSTIC_CODE(0x0045fb70, nfs::math::ResetBounds3D_45fb70);

#endif
