#include "game/render/resources/render_resource_fixups.h"
#include "game/render/textures/frontend_textures.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// FixUpTables, zEcstasy.obj.

namespace nfs::render {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x004FACB0, 63 bytes. eFixUpTables: unless 0x00915FDC is set, and when
// either 0x00915FE0 or 0x00915FE4 is, eFixUpTablesPlat (0x006BF540,
// cdecl) runs and 0x00915FE0, 0x00915FE4 and 0x00915FE8 are cleared.
// Cdecl, bare `ret`.
void FixUpTables_4facb0() {
    if (Global<int>(NFS_AT(bss_00915FDC)) != 0) {
        return;
    }
    if (RenderResourceFixups::ObjectPackagesDirty() == 0 &&
        RenderResourceFixups::TextureBindingsDirty() == 0) {
        return;
    }
    FrontendTextures::ResolveDefaults();
    RenderResourceFixups::ObjectPackagesDirty() = 0;
    RenderResourceFixups::TextureBindingsDirty() = 0;
    Global<int>(NFS_AT(bss_00915FE8)) = 0;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004facb0, nfs::render::FixUpTables_4facb0);
NFS_DIAGNOSTIC_CODE(0x004facb0, nfs::render::FixUpTables_4facb0);
