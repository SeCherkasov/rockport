#include "game/race/session/native_lap_knockout.h"
#include "game/race/racers/racer_standings.h"
#include "game/sim/clock.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace nfs::race::native {
bool NativeLapKnockout::Load(const NativeRaceRoute& route,const NativeQuickRaceEvent& event,
        unsigned racers,std::string& error) {
    const auto* record=route.Attributes().image.Find(0x5cea9d46u,event.collectionKey);
    if(event.type!=3 || !record || racers<2 || racers>rows_.size() || !route.Closed() ||
       !route.Laps() || route.Laps()>15) {
        error="lap knockout requires a closed route and the original racer grid";return false;
    }
    const unsigned perLap=route.Attributes().Number(*record,0x181462dau);
    if(!perLap || perLap>=racers || perLap*route.Laps()>=racers) {
        error="lap knockout has incompatible elimination settings";return false;
    }
    settings_={racers-1,perLap,route.Laps()};count_=racers;begun_=false;
    rows_={};eliminated_.clear();lapGrid_.assign((route.Laps()+1)*16,0);
    race_={&settings_,{},0,lapGrid_.data(),nullptr,int(racers)};
    source_={this,
        [](void* p){return &static_cast<NativeLapKnockout*>(p)->race_;},
        [](void*,void* identity){return int(static_cast<RacerInfo*>(identity)->index+1);},
        [](void* p,lua::ProgressRace*,unsigned index){return &static_cast<NativeLapKnockout*>(p)->rows_.at(index);},
        [](void*){return false;},
        [](void*,const void*){return 0.f;},
        [](void* p,lua::ProgressRace*){static_cast<NativeLapKnockout*>(p)->Sort();},
        [](void*,const void*){return 3;},
        [](void*,const void* p){return static_cast<const Settings*>(p)->perLap;},
        [](void*,const void* p){return static_cast<const Settings*>(p)->opponents;},
        [](void* p,RacerInfo* row){static_cast<NativeLapKnockout*>(p)->Knockout(*row);},
        [](void* p,RacerInfo* row){static_cast<NativeLapKnockout*>(p)->eliminated_.push_back(row->index);}
    };
    error.clear();return true;
}
void NativeLapKnockout::Begin() {
    if(begun_)return;
    begun_=true;
    for(unsigned i=0;i<count_;++i){auto& row=rows_[i];row.index=i;row.position=int(i+1);
        row.raceTimer={sim::SimulationClock::ElapsedSeconds(),0,1};
        lua::StartScriptLap(row,1,source_);
    }
}
void NativeLapKnockout::Sort() {
    std::array<RacerInfo*,16> order;
    for(unsigned i=0;i<count_;++i)order[i]=&rows_[i];
    const RacerStandingsQueries queries{nullptr,[](void*,RacerInfo* row){return float(row->raceTimer.Elapsed());}};
    // SortStandings5FDE80 keeps the records stable and sorts their pointers.
    for(unsigned outer=count_-1;outer>0;--outer)for(unsigned inner=0;inner<outer;++inner)
        if(order[inner]->Precedes(order[outer],queries))std::swap(order[inner],order[outer]);
    for(unsigned i=0;i<count_;++i)order[i]->position=int(i+1);
}
void NativeLapKnockout::Knockout(RacerInfo& row) {
    if(row.finished)return;
    // StopTimers600210 and its standings refresh, without a legacy global owner.
    row.stopFlags[0]=1;
    row.raceTimer.Stop();row.lapTimer.Stop();row.checkpointTimer.Stop();
    Sort();
}
bool NativeLapKnockout::Observe(unsigned index,const NativeRaceProgress& progress,std::string& error) {
    if(!begun_ || index>=count_ || progress.lap>settings_.laps ||
       !std::isfinite(progress.fraction) || progress.fraction<0 || progress.fraction>1) {
        error="invalid physical lap knockout progress";return false;
    }
    auto& row=rows_[index];
    if(row.stopFlags[0] || row.finished){error.clear();return true;}
    if(progress.lap<unsigned(row.lapIndex)){error="lap knockout progress moved backwards";return false;}
    row.distancePercent=progress.fraction*100;
    while(unsigned(row.lapIndex)<progress.lap && !row.stopFlags[0]) {
        // CompleteScriptLap611850 counts all rows already at this lap and
        // knocks out the unreached active rows only at the native threshold.
        lua::RacerProgressArguments arguments{&row,unsigned(row.lapIndex)+1};
        lua::CompleteScriptLap(arguments,source_);
    }
    if(progress.finished && !row.stopFlags[0]) {
        row.raceTimer.Stop();row.lapTimer.Stop();row.checkpointTimer.Stop();row.finished=1;
    }
    Sort();error.clear();return true;
}
std::vector<unsigned> NativeLapKnockout::TakeEliminations(){return std::exchange(eliminated_,{});}
}
