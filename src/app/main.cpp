#if defined(__x86_64__)
#include "game/frontend/engine/native_frontend_session.h"
#else
#include "game/runtime/lifecycle.h"
#endif
#include "platform/startup.h"

namespace nfs::app {
int Run(const platform::LaunchArguments& arguments) {
    const platform::ProcessSession process;
    if (!process.IsReady()) return 1;

    const platform::RuntimeSession runtime(arguments);
    if (!runtime.IsReady()) return 1;

#if defined(__x86_64__)
    return frontend::native::RunFrontend();
#else
    game::GameSession game(arguments.count, arguments.values);
    if (game.IsReady()) game.Run();
    return 0;
#endif
}
}  // namespace nfs::app

#ifdef NFS_GAME_DLL
extern "C" __declspec(dllexport) int RockportMain(int argc, char** argv, char** environment) {
#else
int main(int argc, char** argv, char** environment) {
#endif
    const nfs::platform::LaunchArguments arguments{argc, argv, environment};
    return nfs::platform::RunWithNativeExceptions(&nfs::app::Run, arguments);
}
