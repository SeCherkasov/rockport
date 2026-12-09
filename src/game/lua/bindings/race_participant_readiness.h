#pragma once

namespace nfs::lua {

class RaceParticipantReadiness final {
public:
    static void SetStaging(unsigned staging);
    static void SetStagingIncoming(volatile unsigned* staging);
    static bool AllHumanPlayersDone();
    static void NotifyCountdownDone();

private:
    static void* FindPlayer(void* racer);
    static void SetStagingHeld(unsigned staging, int initialCount,
                               volatile unsigned* originalStaging);
    static void PublishEngineRev(volatile unsigned* originalStaging);
    static void ResetCountdownClock();
};

} // namespace nfs::lua
