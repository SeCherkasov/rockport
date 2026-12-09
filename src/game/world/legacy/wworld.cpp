#include "game/world/triggers/world_publication.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void SimSurface_InitSystem();
void* NFS_THISCALL WWorld_WWorld(void* self);
}  // namespace nfs::attrib
namespace nfs::memory {
}  // namespace nfs::memory



// WWorld, zWorld2.obj.

namespace nfs::world {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007708F0, 104 bytes. Makes the world singleton at 0x009B3918 on first
// use: 0x24 bytes from gFastMem (0x005D29D0), the constructor 0x007708B0,
// null when the allocation fails; then the surface system is set up
// (0x006E9790). Nothing when it already exists. The EH frame only unwinds
// the new. Cdecl, bare `ret`.
using WorldInit7708f0CtorFn = void* NFS_THISCALL(void* self);
using WorldInit7708f0SurfacesFn = void();

void InitWorld_7708f0() {
    if (NFS_OBJ(publishedWorldState) != nullptr) {
        return;
    }
    void* const block = ::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, 0x24u, nullptr);
    NFS_OBJ(publishedWorldState) =
        block != nullptr
            ? ::nfs::Named<WorldInit7708f0CtorFn>(&::nfs::attrib::WWorld_WWorld)(block)
            : nullptr;
    ::nfs::Named<WorldInit7708f0SurfacesFn>(&::nfs::attrib::SimSurface_InitSystem)();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007708f0, nfs::world::InitWorld_7708f0);
NFS_DIAGNOSTIC_CODE(0x007708f0, nfs::world::InitWorld_7708f0);
