#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// SetOneFlagBit, zSpeech.obj.

namespace nfs::sweep03 {
// ---------------------------------------------------------------------------
// Bit helpers.

// 0x00701710: set one of 24 flag bits into *out by index, or fail.
bool SetOneFlagBit(int index, unsigned* out) {
    if (static_cast<unsigned>(index) > 0x17u) {
        return false;
    }
    *out = 1u << index;
    return true;
}

}  // namespace nfs::sweep03

// ---------------------------------------------------------------------------

NFS_BIND_CODE(0x00701710, nfs::sweep03::SetOneFlagBit);
NFS_DIAGNOSTIC_CODE(0x00701710, nfs::sweep03::SetOneFlagBit);
