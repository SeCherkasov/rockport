#pragma once
#include "game/race/routes/native_race_route.h"
#include "game/race/racers/racer_gameplay.h"
#include "game/race/racers/racer_standings.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/math/precision_arithmetic.h"
#include "core/hash.h"
#include <bit>
#include <cmath>
#include <utility>

namespace nfs::race::native {
// Basicrace triggerenter_4, notifyraceplacement and notifyracetimesectick:
// improve each physical trap's best speed, then charge unfinished racers on
// elapsed-second notifications after the first actual finish.
class NativeSpeedtrap final:private RacerFinishServices {
public:
    struct Notice {unsigned racer=0;float metresPerSecond=0;};
    bool Load(const NativeRaceRoute& route,const NativeQuickRaceEvent& event,unsigned racers,std::string& error) {
        if(!racers||racers>16){error="invalid speedtrap racer count";return false;}
        const auto& attrs=route.Attributes();
        const auto* race=attrs.image.Find(0x5cea9d46u,event.collectionKey);
        if(!race){error="missing speedtrap event collection";return false;}
        penalty_=std::bit_cast<int>(attrs.Number(*race,0x26fd42b0u));
        unsigned count=0;attrs.Value(*race,0x822179d1u,0,&count);
        if(!count||count>16||penalty_<0){error="invalid authored speedtrap list or overtime penalty";return false;}
        for(unsigned i=0;i<count;++i){
            Gate gate;
            const unsigned key=attrs.Number(*race,0x822179d1u,i);
            const auto* collection=attrs.image.Find(0x5cea9d46u,key);
            if(!collection||!route.ReadPlacement(key,gate.pose,error))return false;
            gate.threshold=std::bit_cast<float>(attrs.Number(*collection,HashString("ThreshholdSpeed")));
            if(!std::isfinite(gate.threshold)||gate.threshold<0){error="invalid speedtrap threshold";return false;}
            gates_.push_back(gate);
        }
        rows_.resize(racers);touching_.resize(racers);records_.resize(racers);
        for(unsigned i=0;i<racers;++i){rows_[i].index=i;rows_[i].position=i+1;if(i)rows_[i].driver=&rows_[i];}
        error.clear();return true;
    }
    void Observe(unsigned racer,const car::NativeDrivingVehicle& vehicle,const NativeRaceProgress& progress,float seconds,float elapsed) {
        auto& row=rows_.at(racer);
        if(row.finished)return;
        row.raceTimer.accumulated=elapsed;
        row.distancePercent=progress.fraction*100;row.lapIndex=progress.lap;
        for(unsigned i=0;i<gates_.size();++i){
            const bool inside=NativeVehicleTouchesRaceTrigger(vehicle,gates_[i].pose,seconds);
            const bool entered=inside&&!touching_[racer][i];touching_[racer][i]=inside;
            if(!entered)continue;
            math::WithPrecision([&]<class Real>(){
                const float speed=math::StoreCalculation32(Real(vehicle.State().speed)*Real(3.6f));
                const float previous=records_[racer][i];
                if(speed<gates_[i].threshold || !(speed>previous))return;
                const float difference=math::StoreCalculation32(Real(speed)-Real(previous));
                row.standingsMetric=math::StoreCalculation32(Real(row.standingsMetric)+Real(difference));
                records_[racer][i]=speed;
                // NotifySpeedTrapTriggered60A7B0 narrows km/h*.27778
                // separately from the Lua TrapRecords/banked-point values.
                const float measured=math::StoreCalculation32(Real(speed)*Real(.27778f));
                row.unk_78[i]=std::bit_cast<unsigned>(measured);
                row.unk_b8[i]=row.position;
                notices_.push_back({racer,measured});
            });
        }
        if(progress.finished){row.finished=1;suddenDeath_=true;}
    }
    void Tick(float elapsed){
        const int second=int(elapsed);
        if(second<=lastSecond_)return;
        lastSecond_=second;
        if(!suddenDeath_)return;
        for(auto& row:rows_)if(!row.finished)
            math::WithPrecision([&]<class Real>(){
                const float value=math::StoreCalculation32(Real(row.standingsMetric)-Real(penalty_));
                row.standingsMetric=value<0?0:value;
            });
    }
    void Finalize(){
        if(finalized_)return;
        finalized_=true;
        // FinalizeRaceStatistics6007B0 projects unfinished AI and applies the
        // same authored overtime multiplier, with its original rounding.
        for(auto& row:rows_)FinalizeRacerStatistics(row,*this);
    }
    float Score(unsigned racer)const{return rows_.at(racer).standingsMetric;}
    float Elapsed(unsigned racer)const{return rows_.at(racer).raceTimer.accumulated;}
    std::vector<Notice> TakeNotices(){return std::exchange(notices_,{});}
    std::vector<float> RecordedSpeeds(unsigned racer)const{
        std::vector<float> speeds;
        for(unsigned trap=0;trap<gates_.size();++trap)speeds.push_back(std::bit_cast<float>(rows_.at(racer).unk_78[trap]));
        return speeds;
    }
    std::vector<unsigned> RecordedRanks(unsigned racer)const{
        std::vector<unsigned> ranks;
        for(unsigned trap=0;trap<gates_.size();++trap){
            // SortCheckpointRankings5DBD80 compares the narrowed m/s cells,
            // then publishes an ordinal even for a missing (zero) crossing.
            std::vector<unsigned> order(rows_.size());
            for(unsigned i=0;i<order.size();++i)order[i]=i;
            for(int last=int(order.size())-1;last>0;--last)for(int i=0;i<last;++i)
                if(std::bit_cast<float>(rows_[order[i]].unk_78[trap])<std::bit_cast<float>(rows_[order[last]].unk_78[trap]))
                    std::swap(order[i],order[last]);
            ranks.push_back(unsigned(std::find(order.begin(),order.end(),racer)-order.begin())+1);
        }
        return ranks;
    }
    std::vector<unsigned> Order() {
        std::vector<unsigned> order(rows_.size());
        for(unsigned i=0;i<order.size();++i)order[i]=i;
        const RacerStandingsQueries queries{nullptr,[](void*,RacerInfo* row){return row->raceTimer.accumulated;}};
        // SortStandings5FDE80: retain its comparator order, metric gate and
        // fallback Precedes5E31D0 rather than imposing a new tie breaker.
        for(int outer=int(order.size())-1;outer>0;--outer)for(int inner=0;inner<outer;++inner){
            auto& first=rows_[order[inner]];auto& second=rows_[order[outer]];
            const bool exchange=math::WithPrecision([&]<class Real>(){
                return Real(first.standingsMetric)+Real(second.standingsMetric)>Real(1)
                    ? first.standingsMetric<second.standingsMetric:first.Precedes(&second,queries);
            });
            if(exchange)std::swap(order[inner],order[outer]);
        }
        for(unsigned i=0;i<order.size();++i)rows_[order[i]].position=i+1;
        return order;
    }
private:
    struct Gate {NativeRacePose pose;float threshold=0;};
    std::vector<Gate> gates_;
    std::vector<RacerInfo> rows_;
    std::vector<std::array<bool,16>> touching_;
    std::vector<std::array<float,16>> records_;
    std::vector<Notice> notices_;
    int penalty_=0,lastSecond_=0;
    bool suddenDeath_=false,finalized_=false;
    float Now()override{return 0;}
    int RaceType()override{return 5;}
    int ProjectedChargeCount()override{return penalty_;}
    bool HasLapGrid()override{return false;}
    int LapCount()override{return 1;}
    unsigned ReadLapCell(unsigned,unsigned)override{return 0;}
    void WriteLapCell(unsigned,unsigned,unsigned)override{}
    bool FinishVelocity(unsigned,float*)override{return false;}
};
}
