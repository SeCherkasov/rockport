#pragma once

#include "game/race/session/native_race_police_spawns.h"
#include "core/hash.h"
#include <algorithm>
#include <bit>
#include <cmath>

namespace nfs::race::native {
// stategraph_basicrace's milestone-progress/perpescaped handlers retain the
// threshold crossing, then award a challenge only after a real evasion.
class NativePursuitChallenge {
public:
    static bool SupportsGoal(unsigned name){
        return name==HashString("pursuit_length")||name==HashString("pursuit_evasion_time")||
            name==HashString("bounty_in_pursuit")||name==HashString("cost_to_state_in_pursuit")||
            name==HashString("cops_damaged")||name==HashString("total_infractions")||
            name==HashString("roadblocks_dodged")||name==HashString("tire_spikes_dodged");
    }
    bool Load(const NativeRaceRoute& route,const NativeQuickRaceEvent& event,std::string& error){
        const auto& a=route.Attributes();const auto* c=a.image.Find(0x5cea9d46u,event.collectionKey);
        if(event.type!=8||event.group!=19||!c){error="pursuit challenge requires its authored gameplay event";return false;}
        NativePursuitChallenge next;
        next.name_=HashString(a.Text(*c,0x704f72e8u).c_str());
        next.ordinal_=a.Number(*c,0xdb89ab5cu);
        next.target_=std::bit_cast<float>(a.Number(*c,0x4e90219du));
        next.bigger_=a.Flag(*c,0x0896d043u);
        next.timeLimit_=std::bit_cast<float>(a.Number(*c,0x7585f041u));
        next.heat_=float(std::bit_cast<int>(a.Number(*c,0xe4211f4fu)));
        next.maximumHeat_=std::bit_cast<float>(a.Number(*c,0xf5a03629u));
        if(!std::isfinite(next.target_)||!(next.target_>0)||!std::isfinite(next.timeLimit_)||next.timeLimit_<0||
           !std::isfinite(next.heat_)||next.heat_<1||!std::isfinite(next.maximumHeat_)){
            error="invalid authored pursuit challenge threshold, deadline or heat";return false;
        }
        if(!SupportsGoal(next.name_)){
            error="unsupported authored pursuit challenge goal";return false;
        }
        if(!ReadNativeRacePoliceSpawns(a,*c,next.cops_,error))return false;
        *this=std::move(next);error.clear();return true;
    }
    void Observe(float step,const ai::NativePursuitSnapshot& pursuit){
        using Phase=ai::NativePursuitPhase;
        if(done_)return;
        // GameplayManager::UpdatePursuit6013F0 writes RaceStatus+197C from
        // IPursuit::state==2. SynchronizeFrameClock pauses its deadline in cooldown.
        if(pursuit.phase!=Phase::Cooldown)clock_=float(math::Calculation(clock_)+step);
        if(name_==HashString("pursuit_length")||name_==HashString("pursuit_evasion_time"))value_=pursuit.duration;
        else if(name_==HashString("bounty_in_pursuit"))value_=float(pursuit.bounty);
        else if(name_==HashString("cost_to_state_in_pursuit"))value_=float(pursuit.CostToState());
        else if(name_==HashString("cops_damaged"))value_=float(pursuit.copsDamaged);
        else if(name_==HashString("total_infractions"))value_=float(std::popcount(pursuit.infractions));
        else if(name_==HashString("roadblocks_dodged"))value_=float(pursuit.roadblocksDodged);
        else if(name_==HashString("tire_spikes_dodged"))value_=float(pursuit.spikeStripsDodged);
        if(name_!=HashString("pursuit_evasion_time")||pursuit.phase==Phase::Evaded)
            reached_=reached_||(bigger_?value_>=target_:value_<=target_);
        if(pursuit.phase==Phase::Evaded&&pursuit.resultReady){done_=true;won_=reached_;}
        else if(pursuit.phase==Phase::Busted&&pursuit.resultReady)done_=true;
        else if(timeLimit_>0&&clock_>=timeLimit_){done_=true;expired_=true;}
    }
    bool Done()const{return done_;}bool Won()const{return won_;}bool Reached()const{return reached_;}
    bool Expired()const{return expired_;}
    float Value()const{return value_;}float Target()const{return target_;}
    unsigned Name()const{return name_;}
    unsigned Ordinal()const{return ordinal_;}
    float TimeLimit()const{return timeLimit_;}
    float Remaining()const{return std::max(0.f,float(math::Calculation(timeLimit_)-clock_));}
    float Heat()const{return heat_;}float MaximumHeat()const{return std::max(heat_,maximumHeat_);}
    std::span<const ai::NativePoliceSpawn> Cops()const{return cops_;}
private:
    unsigned name_=0,ordinal_=0;float target_=0,value_=0,timeLimit_=0,clock_=0,heat_=1,maximumHeat_=5;
    bool bigger_=true,reached_=false,done_=false,won_=false,expired_=false;
    std::vector<ai::NativePoliceSpawn> cops_;
};
}
