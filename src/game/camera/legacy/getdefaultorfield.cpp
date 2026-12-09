#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep05 {

// ---------------------------------------------------------------------------
// Group E: list walks, struct copies and small misc functions.

// 0x00481B40 (vtable_00895238 slot 8): returns a 16-byte value through the
// hidden out-pointer (ret 4 pops it -- the thiscall struct-return
// convention). When the global flag byte at 0x00911038 is set, the value
// comes from a fixed template {0, 0, 0, 0x00890978} instead of from
// self+0x40.
void* NFS_THISCALL GetDefaultOrField_481b40(void* self, void* outPtr) {
    static const unsigned kDefault[4] = {0, 0, 0, NFS_AT(sharedZeroSentinel)};
    const unsigned char flag = *nfs::OpaqueAt<const unsigned char>(NFS_AT(bss_00911038));
    const unsigned* source = flag != 0
        ? kDefault
        : reinterpret_cast<const unsigned*>(static_cast<unsigned char*>(self) + 0x40);
    unsigned* dest = static_cast<unsigned*>(outPtr);
    dest[0] = source[0];
    dest[1] = source[1];
    dest[2] = source[2];
    dest[3] = source[3];
    return outPtr;
}

}  // namespace nfs::sweep05

// Group E: list walks and small misc functions.
NFS_BIND_CODE(0x00481B40, nfs::sweep05::GetDefaultOrField_481b40);
NFS_DIAGNOSTIC_CODE(0x00481B40, nfs::sweep05::GetDefaultOrField_481b40);
