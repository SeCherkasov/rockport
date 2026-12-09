#include "game/render/shaders/shader_registry.h"
#include "game/render/device/resources.h"
#include "game/render/device/occlusion_queries.h"
#include "game/render/lifecycle.h"
#include "game/render/postprocess/xbox360_renderer.h"
#include "game/file/bfile_system.h"
#include "game/render/resources/retirement.h"
#include "core/original.h"
#include "platform/render.h"
#include "platform/window.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

void ShutdownRenderer() {
    platform::window::Destroy(
        *reinterpret_cast<void**>(NFS_AT(bss_00982BF4)));

    // Exclusive materials retain game textures. Release them and restore the
    // borrowed frame bank before registry destruction and forced texture drains.
    xbox360::ReleaseGameResources(*reinterpret_cast<void**>(NFS_AT(bss_00982BDC)));
    ShaderRegistry::Destroy();
    ResourceRetirement::Current().DrainOwnedAndHeld();
    ResourceRetirement::Current().DrainRecordsAndPending();
    DeviceResources::ReleaseRenderResources();
    DeviceResources::ReleaseDeviceObjects();

    OcclusionQueries::Release(OcclusionQueries::Global());

    void* const device = *reinterpret_cast<void**>(NFS_AT(bss_00982BDC));
    ::nfs::platform::render::ReleaseObject(device);
    void* const other = *reinterpret_cast<void**>(NFS_AT(bss_00982BD8));
    ::nfs::platform::render::ReleaseObject(other);

    file::BFileSystem::Shutdown();
}

}  // namespace nfs::render
