#include "game/sim/cinematic_storage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep19 {
}  // namespace nfs::sweep19



// ShouldUpdate, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007459A0, 68 bytes. Whether the car connection should keep updating:
// always while [0x009885C8] is set or the view is anchored on it
// (VehicleRenderConn::IsViewAnchor 0x00744C00, thiscall); otherwise only
// when the counter +0x3CC has reached +0x3C8 and is nonzero and the float
// +0x3D0 is not greater than the argument (fcomp, `test ah,0x41; jne`:
// less, equal and unordered answer true). thiscall, `ret 0x4`.
using Keep7459a0AnchorFn = bool NFS_THISCALL(void* self);

bool NFS_THISCALL ShouldUpdate_7459a0(void* self, float limit) {
    if (Global<unsigned>(::nfs::sim::CinematicDirectorAddress()) != 0 ||
        ::nfs::CodeAt<Keep7459a0AnchorFn>(0x00744c00u)(self)) {
        return true;
    }
    const unsigned counter = At<unsigned>(self, 0x3cc);
    if (counter < At<unsigned>(self, 0x3c8) || counter == 0) {
        return false;
    }
    return !(At<float>(self, 0x3d0) > limit);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007459a0, nfs::world::ShouldUpdate_7459a0);
NFS_DIAGNOSTIC_CODE(0x007459a0, nfs::world::ShouldUpdate_7459a0);
