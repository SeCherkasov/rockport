#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006C2A50. One while either of the two holders is set.
int EitherHeld_6c2a50() {
    if (Global<const void*>(NFS_AT(data_009017E0)) != nullptr) {
        return 1;
    }
    if (Global<const void*>(NFS_AT(data_009017FC)) != nullptr) {
        return 1;
    }
    return 0;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c2a50, nfs::render::EitherHeld_6c2a50);
NFS_DIAGNOSTIC_CODE(0x006c2a50, nfs::render::EitherHeld_6c2a50);
