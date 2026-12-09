#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// HashToTier, zSpeech.obj.

namespace nfs::sweep03 {
// 0x00701190: seven fixed hashes sort into two tiers, everything else fails.
unsigned NFS_THISCALL HashToTier(void* /*self*/, unsigned key) {
    switch (key) {
        case 0x38b38226u:
        case 0x54b10e38u:
        case 0x2e149eacu:
            return 0x20u;
        case 0x7a49cccbu:
        case 0xa4eb6688u:
        case 0xb2f32fe2u:
        case 0xd37c806du:
            return 0x10u;
        default:
            return static_cast<unsigned>(-1);
    }
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x00701190, nfs::sweep03::HashToTier);
NFS_DIAGNOSTIC_CODE(0x00701190, nfs::sweep03::HashToTier);
