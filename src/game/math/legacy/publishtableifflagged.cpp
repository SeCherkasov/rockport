#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/curves/shaker_presets.h"
#include "core/original_data/shared/objects.h"

// PublishTableIfFlagged, zMisc.obj.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x00659880. The table at +0x10 kept or cleared by whether the object already
// held one, but only while the byte at +0x3D of the record says so. The
// original works the choice out with `neg`/`sbb`.
void NFS_THISCALL PublishTableIfFlagged_659880(void* self,
                                               const void* record) {
    if (At<unsigned char>(record, 0x3d) == 0u) {
        return;
    }
    At<unsigned>(self, 0x10) =
        At<unsigned>(self, 0x10) != 0u
            ? reinterpret_cast<unsigned>(DefaultShakerEnvelope()) : 0u;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00659880, nfs::math::PublishTableIfFlagged_659880);
NFS_DIAGNOSTIC_CODE(0x00659880, nfs::math::PublishTableIfFlagged_659880);
