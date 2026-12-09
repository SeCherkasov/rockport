#include "core/hook.h"
#include "game/anim/resources/scene_resource_state.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Unreferenced leaf of zCamera.obj.

namespace nfs::camera {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0046E930, 15 bytes. The first word of the object whose pointer is kept
// at 0x0090D9E4, or zero when there is none. Cdecl, `ret`.
unsigned Head_46e930() {
    const unsigned* const object = static_cast<const unsigned*>(::nfs::anim::SceneChunk37060());
    return object != nullptr ? *object : 0u;
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x0046e930, nfs::camera::Head_46e930);
NFS_DIAGNOSTIC_CODE(0x0046e930, nfs::camera::Head_46e930);
