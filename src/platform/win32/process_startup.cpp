// Windows process setup: diagnostics, renderer and resource directory.
// The application owns initialization, its game loop and normal shutdown.

#include <windows.h>

#include "platform/startup.h"
#include "platform/game_directory.h"
#include "platform/perf_capture.h"
#include "platform/render_backend.h"
#include "platform/render_gpu.h"
#include "core/config.h"
#include "core/hook.h"
#include "core/log.h"
#include "platform/win32/collidewatch.h"
#include "platform/win32/crash.h"
#include "platform/win32/strmtrap.h"
#include "platform/win32/watchdog.h"

namespace nfs::platform {
bool PrepareProcess() {
    LogInit();
    InstallCrashHandler();
    LogInfo("тел по адресам оригинала: %u", RegisteredCount());
    LoadConfig();
    if (!render::InitializeBackend()) {
        MessageBoxA(nullptr, "Renderer initialization failed. Check rockport.log "
                    "and the renderer setting in rockport.cfg.", "Rockport", MB_ICONERROR);
        return false;
    }
    StartWatchdog();

    if (!EnterGameDirectory()) {
        MessageBoxA(nullptr, "Game files not found. Copy the contents of the "
                    "retail Need for Speed Most Wanted folder (GLOBAL, CARS, "
                    "TRACKS, ...) into the \"data\" folder next to this "
                    "executable.", "Rockport", MB_ICONERROR);
        return false;
    }

    ArmWatches();
    StartProfiler();
    StartCollideWatch();
    StartStreamTrap();

    return true;
}

void FinishProcess() {
    if (ConfiguredRenderBackend() == RenderBackend::Vulkan) {
        render::gpu::FlushVulkanPipelineCaches();
    }
    LogProcessExit();
    perf::Flush();
    LogShutdown();
}
}  // namespace nfs::platform
