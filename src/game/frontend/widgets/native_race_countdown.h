#pragma once

#include "game/frontend/packages/native_package.h"
#include <span>
#include <string>
#include <vector>

namespace nfs::frontend::native {
// Notifications preserve the original start/gate/audio seams. The session owns
// vehicle controls and the sound bank; this widget owns the authored HUD art.
enum class RaceCountdownCue { ArmStart, ThreeTwoOne, Go, Hide };
class NativeRaceCountdown {
public:
    bool BindPackage(NativePackage&, std::string& error);
    void Start();
    // 5679B0 consumes the preceding published world stamp in .25 ms ticks.
    void Advance(std::int32_t worldTicks);
    bool Active() const { return step_>0; }
    float RemainingSeconds() const;
    bool TakeStarted();
    std::span<const RaceCountdownCue> PendingCues() const { return cues_; }
    void ClearCues() { cues_.clear(); }
    static constexpr std::uint32_t StartedMessage = 0x20d60dbfu;
private:
    void Publish();
    NativeObject *group_=nullptr,*digit_=nullptr,*shadow_=nullptr;
    int step_=-1;
    std::int32_t startTick_=0,currentTick_=0;
    bool started_=false;
    std::vector<RaceCountdownCue> cues_;
};
}
