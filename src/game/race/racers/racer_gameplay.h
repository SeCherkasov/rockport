#pragma once
#include "game/race/racers/racer_info.h"

namespace nfs::race {
class RacerProgressServices {
  public:
    virtual bool ResolveVehicle(RacerInfo& racer) = 0;
    virtual bool EngineShare(math::Calculation& share) = 0;
    virtual bool OwnerActive() = 0;
    virtual void Velocity(float* velocity) = 0;
    virtual float AwardTime(RacerInfo& racer) = 0;
    virtual float ProgressCap() = 0;
    virtual float FirstLapLength() = 0;
    virtual float LaterLapLength() = 0;
    virtual float Measure() = 0;
    virtual math::Calculation SectionLength(unsigned section, int lap) = 0;
    virtual math::Calculation LapSpan(unsigned lap) = 0;
    virtual float DistanceThreshold();
    virtual float SpeedThreshold();
    virtual ~RacerProgressServices() = default;
};
void UpdateRacerProgress(RacerInfo& racer, float step, RacerProgressServices& services);
float RaceProgressAverage(float weightedProgress, float totalWeight);
void AccumulateRaceProgress(float& weightedProgress, float& totalWeight, int drivers, bool hasDriver,
                            float progress);

class RacerClock {
  public:
    virtual float Now() = 0;
    virtual ~RacerClock() = default;
};
math::Calculation RacerElapsed(const volatile time::Timer& timer, RacerClock& clock);
bool RecordRacerProgressSplit(RacerInfo& racer, RacerClock& clock);
float RacerFinishSpeed(const float* velocity);
float ProjectedRaceTime(float elapsed, float progressPercent);

class RacerFinishServices : public RacerClock {
  public:
    virtual int RaceType() = 0;
    virtual int ProjectedChargeCount() = 0;
    virtual bool HasLapGrid() = 0;
    virtual int LapCount() = 0;
    virtual unsigned ReadLapCell(unsigned row, unsigned column) = 0;
    virtual void WriteLapCell(unsigned row, unsigned column, unsigned value) = 0;
    virtual bool FinishVelocity(unsigned racerHandle, float* velocity) = 0;
};
void FinishRacer(RacerInfo& racer, RacerFinishServices& services);
void FinalizeRacerStatistics(RacerInfo& racer, RacerFinishServices& services);
} // namespace nfs::race
