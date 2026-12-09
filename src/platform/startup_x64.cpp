#include "platform/startup.h"

#include "core/config.h"
#include "core/log.h"
#include "game/runtime/floating_point_environment.h"
#include "platform/fp_environment.h"
#include "platform/fixed_task_pool.h"
#include "platform/game_directory.h"
#include "platform/perf_capture.h"
#include "platform/render_backend.h"
#include "platform/render_gpu.h"

#include <exception>

#ifndef _WIN32
#include <SDL2/SDL.h>
#endif

namespace nfs::platform {
namespace {

thread_local bool runtimeInitialized = false;
thread_local NativeFpMode previousFpMode{};
#ifndef _WIN32
bool sdlInitialized = false;
#endif

}  // namespace

bool PrepareProcess() {
    LogInit();
    LoadConfig();
#ifndef _WIN32
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER |
                 SDL_INIT_TIMER) != 0) {
        LogError("SDL initialization: %s", SDL_GetError());
        return false;
    }
    sdlInitialized = true;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
#endif
    if (!render::InitializeBackend()) {
        LogError("Native renderer initialization failed");
        return false;
    }
    return EnterGameDirectory();
}

void FinishProcess() {
    if (ConfiguredRenderBackend() == RenderBackend::Vulkan) {
        render::gpu::FlushVulkanPipelineCaches();
#ifndef _WIN32
        render::gpu::FinishVulkanPresentation();
#endif
    }
    FinishComputeWorkers();
    perf::Flush();
#ifndef _WIN32
    if (sdlInitialized) SDL_Quit();
    sdlInitialized = false;
#endif
    LogShutdown();
}

bool InitializeRuntime(const LaunchArguments& arguments) {
    // GCC's native CRT owns argv, environment, locale and thread-local EH.
    // No legacy 32-bit CRT record is published by this executable.
    if (runtimeInitialized || arguments.count < 0 ||
        (arguments.count != 0 && arguments.values == nullptr)) {
        LogError("Invalid native runtime startup state");
        return false;
    }
    previousFpMode = NativeFpMode::Capture();
    runtime::FloatingPointEnvironment::InitializeRuntime(1);
    runtimeInitialized = true;
    return true;
}

void ShutdownRuntime() {
    if (!runtimeInitialized) return;
    previousFpMode.Apply();
    runtimeInitialized = false;
}

ProcessSession::ProcessSession() : ready_(false) {
    try {
        ready_ = PrepareProcess();
    } catch (...) {
        FinishProcess();
        throw;
    }
}
ProcessSession::~ProcessSession() { FinishProcess(); }

RuntimeSession::RuntimeSession(const LaunchArguments& arguments)
    : ready_(InitializeRuntime(arguments)) {}
RuntimeSession::~RuntimeSession() {
    if (ready_) ShutdownRuntime();
}

int RunWithNativeExceptions(int (*application)(const LaunchArguments&),
                            const LaunchArguments& arguments) {
    try {
        return application(arguments);
    } catch (const std::exception& error) {
        LogError("Native application exception: %s", error.what());
    } catch (...) {
        LogError("Native application exception without a standard description");
    }
    return 1;
}

}  // namespace nfs::platform
