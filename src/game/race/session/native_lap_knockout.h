#pragma once
#include "game/lua/bindings/native_racer_progress.h"
#include "game/race/routes/native_race_route.h"
#include <array>
#include <vector>

namespace nfs::race::native {
// CompleteLap611850 and KnockoutRacer611440 against session-owned racer rows.
// Route crossings are supplied by the physical progress owner; this class
// never moves a car or awards a crossing from elapsed time.
class NativeLapKnockout final {
public:
    bool Load(const NativeRaceRoute&,const NativeQuickRaceEvent&,unsigned racers,std::string& error);
    void Begin();
    bool Observe(unsigned racer,const NativeRaceProgress&,std::string& error);
    bool Eliminated(unsigned racer) const {return rows_.at(racer).stopFlags[0]!=0;}
    bool Finished(unsigned racer) const {return rows_.at(racer).finished!=0;}
    unsigned Position(unsigned racer) const {return unsigned(rows_.at(racer).position);}
    float Elapsed(unsigned racer) const {return float(rows_.at(racer).raceTimer.Elapsed());}
    std::vector<unsigned> TakeEliminations();
private:
    struct Settings {unsigned opponents=0,perLap=0,laps=0;} settings_;
    unsigned count_=0;
    bool begun_=false;
    std::array<RacerInfo,16> rows_{};
    std::vector<unsigned> lapGrid_;
    lua::ProgressRace race_{};
    lua::RacerProgressSource source_{};
    std::vector<unsigned> eliminated_;
    void Sort();
    void Knockout(RacerInfo&);
};
}
