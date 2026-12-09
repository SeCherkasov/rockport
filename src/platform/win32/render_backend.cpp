#include "render_fp_environment.h"
#include "platform/render_backend.h"

#include "core/config.h"
#include "core/log.h"
#include "platform/render.h"
#include "platform/render/native.h"

namespace nfs::platform::render {
bool InitializeBackend() {
    if (ConfiguredRenderBackend() == RenderBackend::Invalid) {
        LogError("рендер: неверная настройка renderer; запуск остановлен");
        return false;
    }
    LogInfo("рендер: %s", BackendName());
    return true;
}
const char* BackendName() {
    switch (ConfiguredRenderBackend()) {
        case RenderBackend::Vulkan:
            return "vulkan";
        case RenderBackend::OpenGL:
            return "opengl";
        default:
            return "invalid";
    }
}
void* NFS_PLATFORM_CALL CreateGraphicsApi() {
    detail::ScopedNativeFpEnvironment fp;
    return native::CreateApi();
}

}  // namespace nfs::platform::render
