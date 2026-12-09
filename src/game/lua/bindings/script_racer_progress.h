#pragma once
#if defined(__x86_64__)
#include "game/lua/bindings/native_racer_progress.h"
#else

namespace nfs::race { struct RacerInfo; }

namespace nfs::lua {
// Script-facing identity and checkpoint progress for the current race.
class ScriptRacerProgress {
public:
    // Script positions are one-based; subtraction deliberately wraps.
    static race::RacerInfo* Record(unsigned position);
    static void* Character(unsigned position);
    static void* Element(int position);
    static void CompleteChallenge(void* racer);
    static void DetachCamera(void* racer);
    static void ReachCheckpoint(void* racer, int checkpoint);
    static bool IsHuman(int position);
    static void CompleteLap(void* racer, int lap);
    static bool AllFinished();
private:
    struct EliminationNotice;
    static void ConstructEliminationNotice(void*);
    static void UnwindEliminationNotice(void*);
    __attribute__((noipa)) static void CompleteLapIncoming(volatile unsigned* arguments);
    __attribute__((noipa)) static void ReachCheckpointIncoming(volatile unsigned* arguments);
};
} // namespace nfs::lua

#endif
