#if defined(__x86_64__)
#include "core/field.h"
namespace nfs::math {
void ResetBounds2D_45f800(void* least, void* greatest) {
    ::nfs::StoreWord(least, 0, 0x7f7fffffu);
    ::nfs::StoreWord(least, 4, 0x7f7fffffu);
    ::nfs::StoreWord(greatest, 0, 0xff7fffffu);
    ::nfs::StoreWord(greatest, 4, 0xff7fffffu);
}
}
#else
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// ResetBounds2D, zBWare.obj.

namespace nfs::math {
// 0x0045F800 and 0x0045FB70 after it. A bounding box opened the wrong way
// round, so that the first thing put into it wins both ends: the least holds
// the largest float there is and the greatest holds its negative. The original
// writes the bit patterns with `mov`, not through the coprocessor.
void ResetBounds2D_45f800(void* least, void* greatest) {
    ::nfs::StoreWord(least, 0x0, 0x7f7fffffu);
    ::nfs::StoreWord(least, 0x4, 0x7f7fffffu);
    ::nfs::StoreWord(greatest, 0x0, 0xff7fffffu);
    ::nfs::StoreWord(greatest, 0x4, 0xff7fffffu);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0045f800, nfs::math::ResetBounds2D_45f800);
NFS_DIAGNOSTIC_CODE(0x0045f800, nfs::math::ResetBounds2D_45f800);

#endif
