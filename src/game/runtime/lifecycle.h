#pragma once

#include "game/runtime/frame_clock.h"

namespace nfs::game {
class GameSession {
public:
    GameSession(int argumentCount, char** arguments);
    ~GameSession();
    GameSession(const GameSession&) = delete;
    GameSession& operator=(const GameSession&) = delete;

    bool IsReady() const { return ready_; }
    void Run();
    // Native666550 completes service shutdown before exiting with status zero.
    [[noreturn]] static void Exit();

private:
    bool Initialize(int argumentCount, char** arguments);
    FrameClock frameClock_;
    bool ready_;
};
}  // namespace nfs::game
