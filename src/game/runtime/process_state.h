#pragma once

namespace nfs::game {

// Process controls borrow the original independent storage cells. They are not
// a contiguous object or the per-GameSession initialization result.
class ProcessState {
public:
    static bool UsesStartupRaceSettings();
    static bool IsQuitRequested();
    static void RequestQuit();
    static void RequestQuitOnce();
    static void ClearFrameFlag();
    // Preserve the two existing volatile access sites without upgrading others.
    static unsigned& QuitRequestWord();
};

}  // namespace nfs::game
