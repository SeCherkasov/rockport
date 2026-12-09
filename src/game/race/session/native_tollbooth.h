#pragma once
#include "game/race/routes/native_race_route.h"
#include "game/race/status/race_gameplay.h"
#include <bit>
#include <cmath>

namespace nfs::race::native {
// AwardBonusTime5FE600 and RemainingRaceTime5FE090. Bonus gates are
// authored checkpoint subtypes; ordinary checkpoints never award time.
class NativeTollbooth final {
public:
    bool Load(const std::filesystem::path&,const NativeRaceRoute& route,
              const NativeQuickRaceEvent& event,std::string& error) {
        const auto& attributes=route.Attributes();
        const auto* race=attributes.image.Find(0x5cea9d46u,event.collectionKey);
        if(!race){error="tollbooth event has no gameplay collection";return false;}
        limit_=std::bit_cast<float>(attributes.Number(*race,0x7585f041u));
        if(!std::isfinite(limit_)||!(limit_>0)){error="invalid authored tollbooth time limit";return false;}
        unsigned count=0;attributes.Value(*race,0x34aae3fcu,0,&count);
        for(unsigned point=0;point<count;++point) {
            const auto* collection=attributes.image.Find(0x5cea9d46u,attributes.Number(*race,0x34aae3fcu,point));
            const auto* parent=collection;
            bool bonus=false;
            for(unsigned depth=0;parent&&depth<1024;++depth) {
                if(parent->key==0x76720f56u){bonus=true;break;}
                parent=attributes.image.Find(parent->owner,parent->parent);
            }
            if(!bonus)continue;
            Gate gate;gate.point=point+1;
            // The authored BonusTime attribute is a signed integer in seconds.
            const int seconds=std::bit_cast<int>(attributes.Number(*collection,0xf52cc30eu));
            if(seconds<0){error="negative authored tollbooth bonus";return false;}
            gate.seconds=float(seconds);gates_.push_back(gate);
        }
        error.clear();return true;
    }
    void Observe(unsigned previousTarget,unsigned target,float elapsed,bool finished) {
        if(expired_)return;
        for(auto& gate:gates_)if(!gate.crossed&&gate.point==previousTarget&&(target!=previousTarget||finished)) {
            gate.crossed=true;++crossed_;
            // AwardBonusTime records the pre-award remainder before adding.
            gate.remaining=Remaining(elapsed);
            bonus_+=gate.seconds;
        }
        if(!finished && Remaining(elapsed)<=0)expired_=true;
    }
    float Remaining(float elapsed) const {
        struct Clock final:RacerClock {float Now() override{return 0;}} clock;
        time::Timer timer{};timer.accumulated=elapsed;
        return float(RemainingRaceTime(limit_,bonus_,timer,clock));
    }
    bool Expired() const{return expired_;}
    unsigned Crossed(bool finished) const{return crossed_+unsigned(finished);}
    unsigned Total() const{return unsigned(gates_.size())+1;}
    std::vector<float> ResultTimes(bool finished,float elapsed) const {
        std::vector<float> times;
        for(const auto& gate:gates_)times.push_back(gate.crossed?gate.remaining:0.f);
        times.push_back(finished?Remaining(elapsed):0.f);return times;
    }
private:
    struct Gate {unsigned point=0;float seconds=0,remaining=0;bool crossed=false;};
    std::vector<Gate> gates_;
    float limit_=0,bonus_=0;
    unsigned crossed_=0;
    bool expired_=false;
};
}
