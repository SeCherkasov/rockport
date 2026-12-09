#include "game/render/models/scene_model.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// HasSolid, zWorld.obj.

namespace nfs::world {
// 0x00749BA0, 57 bytes. Asks whether a solid exists for the key: a local
// eModel (0x18 bytes, +0x8 and +0xC zeroed) is initialised with it
// (eModel::Init 0x00506AF0, thiscall, `ret 0x4`), its +0xC tested and the
// model uninitialised (0x00501480, thiscall). Cdecl, bare `ret`.

unsigned HasSolid_749ba0(unsigned key) {
    unsigned model[6];
    static_assert(sizeof(model) == 0x18);
    model[2] = 0;
    model[3] = 0;
    reinterpret_cast<::nfs::render::SceneModel*>(model)->Initialize(key);
    const unsigned found = model[3] != 0 ? 1u : 0u;
    reinterpret_cast<::nfs::render::SceneModel*>(model)->Release();
    return found;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00749ba0, nfs::world::HasSolid_749ba0);
NFS_DIAGNOSTIC_CODE(0x00749ba0, nfs::world::HasSolid_749ba0);
