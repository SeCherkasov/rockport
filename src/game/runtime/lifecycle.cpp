#include "game/time/published_clock_ticks.h"
#include "game/runtime/process_state.h"
#include "game/race/session/session_race_settings.h"
#include "game/runtime/lifecycle.h"
#include "game/init/startup/process_instance_limit.h"
#include "game/runtime/process_shutdown.h"
#include "game/runtime/initialization.h"
#include "game/runtime/frame.h"
#include "game/sim/scheduler.h"
#include "game/runtime/flow/manager.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/dead/objects.h"
#include "game/file/original_data/objects.h"
#include "game/nis/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::game {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}  // namespace

bool GameSession::Initialize(int argumentCount, char** arguments) {
    if (init::ProcessInstanceLimit::Exceeds(
            reinterpret_cast<const char*>(NFS_AT(rdata_008A9160)), 1)) {
        return false;
    }
    GameServices::Initialize(argumentCount, arguments);
    if (ProcessState::UsesStartupRaceSettings()) {
        ::nfs::race::SessionRaceSettings::RestoreFromStartupSettings();
    } else {
        GameFlowManager::Current().LoadFrontend();
    }
    frameClock_.Reset();
    sim::CurrentScheduler()->ResetClock(NFS_OBJ(publishedWallClockTicks));
    return true;
}

void GameSession::Run() {
    if (!ready_) return;
    while (!ProcessState::IsQuitRequested()) {
        const auto ticks = frameClock_.Poll();
        if (!ticks) continue;
        UpdateFrame(*ticks);
        ProcessState::ClearFrameFlag();
    }
}

[[noreturn]] void GameSession::Exit() {
    GameServices::Shutdown();
    runtime::ProcessShutdown::Run(0, 1, 0);
    __builtin_unreachable();
}

GameSession::GameSession(int argumentCount, char** arguments)
    : ready_(Initialize(argumentCount, arguments)) {}

GameSession::~GameSession() {
    if (ready_) GameServices::Shutdown();
}

}  // namespace nfs::game

NFS_BIND_CODE(0x00666550, nfs::game::GameSession::Exit);
NFS_DIAGNOSTIC_CODE(0x00666550, nfs::game::GameSession::Exit);
