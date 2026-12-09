#pragma once
#include "game/race/racers/racer_gameplay.h"

namespace nfs::race {
math::Calculation RemainingRaceTime(float timeLimit, float bonus, const time::Timer& timer,
                                    RacerClock& clock);
struct RaceFrameState {
    RacerInfo* racers{};
    int racerCount{};
    unsigned racePhase{};
    unsigned char binTransitionRequested{}, binEntryPending{};
    void* pendingActivity{};
    void* parameters{};
    time::Timer masterTimer{};
    unsigned char timerPauseRequested{}, timeExpired{}, loadingNotificationArmed{};
    float bonusTime{}, averageRaceProgress{};
    int lastNotifiedSecond{};
};
class RaceFrameServices : public RacerClock {
  public:
    virtual unsigned CurrentBinNumber() = 0;
    virtual void EnterBin(unsigned number) = 0;
    virtual bool ReleasePendingActivity(void* activity) = 0;
    virtual RacerProgressServices& ProgressServices(RacerInfo& racer) = 0;
    virtual void SortStandings() = 0;
    virtual bool TimeLimitEnabled() = 0;
    virtual float TimeLimit() = 0;
    virtual int PublishedRaceType() = 0;
    virtual void PostFrameTime(float elapsed, bool enabled, float remaining) = 0;
    virtual void PostElapsedSecond(float elapsed) = 0;
    virtual void PostExpiredTime() = 0;
    virtual void RetireRacer(unsigned racerHandle) = 0;
    virtual bool HasUnreadyAudible() = 0;
    virtual bool HasUnreadyRenderable() = 0;
    virtual bool StockCarsStopped() = 0;
    virtual bool LoadingInProgress() = 0;
    virtual bool ListenerBusy() = 0;
    virtual bool LoadPending() = 0;
    virtual void PostLoadingComplete() = 0;
};
void UpdateRaceFrame(RaceFrameState& race, volatile unsigned& stepBits, RaceFrameServices& services);
} // namespace nfs::race
