#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Readers of float tables owned by the renderer.

namespace nfs::render {

// 0x004D2790, 12 bytes. The float `index` of the table at 0x009142C8,
// loaded as is. Dead in the retail build. cdecl, `ret`.
float TableFloat_4d2790(int index) {
    return reinterpret_cast<const float*>(NFS_AT(bss_009142C8))[index];
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004d2790, nfs::render::TableFloat_4d2790);
NFS_DIAGNOSTIC_CODE(0x004d2790, nfs::render::TableFloat_4d2790);
