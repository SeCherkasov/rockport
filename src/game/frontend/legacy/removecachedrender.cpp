#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/cfengrender.h"
#include "game/frontend/screens/screen_layer_records.h"
#include "game/frontend/original_data/objects.h"

#include "game/memory/pools/objpool.h"



// RemoveCachedRender, zFe2.obj.

namespace nfs::frontend {
namespace {


template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0059AAE0, 58 bytes. cFEngRender::RemoveCachedRender: the cached
// render object (+0x58 of the first argument) is detached, cleared with
// the second argument (FERenderObject::Clear, 0x00591A00, thiscall,
// `ret 0x4`), destroyed (0x00591450, thiscall) and returned to its pool
// ([0x0091CF9C], Pool_Free 0x00463CA0, cdecl). ecx is never read: stdcall,
// `ret 0x8`.
using Clear59aae0Fn = void NFS_THISCALL(void* self, void* with);
using Destroy59aae0Fn = void* NFS_THISCALL (void* self);
using PoolFree59aae0Fn = void(void* pool, void* block);

void NFS_THISCALL RemoveCachedRender_59aae0(void* /*self*/, void* object, void* with) {
    auto* const render2 = static_cast<cFEngRender*>(object);
    void* const render = render2->field_58;
    if (render == nullptr) {
        return;
    }
    render2->field_58 = nullptr;
    ::nfs::CodeAt<Clear59aae0Fn>(0x00591a00u)(render, with);
    screen_layer_entries::DrainFromScreen(render);
    ::nfs::CodeAt<PoolFree59aae0Fn>(0x00463ca0u)(
        NFS_OBJ(bss_0091CF9C), render);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059aae0, nfs::frontend::RemoveCachedRender_59aae0);
NFS_DIAGNOSTIC_CODE(0x0059aae0, nfs::frontend::RemoveCachedRender_59aae0);
