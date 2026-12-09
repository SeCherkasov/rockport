#include "game/ai/racing/native_race_catch_up.h"
#include "game/ai/pursuit/catch_up_application.h"
#include "game/math/scalar/random_state.h"
#include "game/math/scalar/random.h"
#include "game/string/numbers/number_list.h"
#include "platform/game_directory.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <fstream>
#include <sstream>

namespace nfs::ai {
namespace {
float Float(unsigned value){return std::bit_cast<float>(value);}
unsigned Bits(float value){return std::bit_cast<unsigned>(value);}
}
void NativeRaceCatchUpHistory::Initialize(){
    const unsigned derivative=5,scale=Bits(1.f);
    error_.Initialize(10,derivative,scale);
    initialized_=true;
    // CreateCatchUpHistory43CFF0 consumes one real random phase per new AI.
    phase_=static_cast<float>(math::RandomScaled(1.f));
}
NativeRaceCatchUpHistory::~NativeRaceCatchUpHistory(){if(initialized_)error_.Destroy();}
float NativeRaceCatchUpHistory::Factor(float baseSkill)const{
    // AIVehicle+4C, slotCC -> 409340; round the sum before upper clamp.
    return math::WithPrecision([&]<class Real>(){
        const Real wide=Real(baseSkill)+Real(weight_);
        volatile float rounded=static_cast<float>(wide);
        if(!(wide>0))return 0.f;
        return rounded>1?1.f:float(rounded);
    });
}
bool NativeRaceCatchUp::Initialize(const attrib::NativeAttributeAccess& data,unsigned key,
    bool career,bool enabled,float rating,unsigned raceType,std::string& error){
    const auto* event=data.image.Find(0x5cea9d46u,key);
    if(!event){error="catch-up has no actual gameplay event";return false;}
    std::ifstream file(platform::BundledAssetPath("manifests/catchup-curves.txt"));
    if(!file){error="cannot open catchup-curves.txt";return false;}
    unsigned seen=0;std::string line;
    while(std::getline(file,line)){
        std::istringstream input(line);std::string role;if(!(input>>role)||role.starts_with('#'))continue;
        unsigned bit=role=="bands"?1:role=="positive"?2:role=="negative"?4:0;
        if(!bit||(seen&bit)){error="invalid catch-up table role";return false;}
        auto& samples=bit==1?bands_:bit==2?positive_.samples:negative_.samples;
        for(auto& value:samples){unsigned word;if(!(input>>std::hex>>word)){error="invalid catch-up table word";return false;}value=Float(word);if(!std::isfinite(value)){error="nonfinite catch-up table sample";return false;}}
        std::string extra;if(input>>extra){error="extra catch-up table word";return false;}seen|=bit;
    }
    if(seen!=7){error="incomplete catch-up table bindings";return false;}
    positive_.table={3,0,1,2,positive_.samples.data()};
    negative_.table={3,0,1,2,negative_.samples.data()};
    mode_=career?2:0;raceType_=raceType;subject_=&settings_;
    settings_.curveOverride=data.Flag(*event,0x9eb17c1eu);
    settings_.opponentOverride=data.Flag(*event,0xff5ee5d6u);
    settings_.enabled=enabled; // Includes the actual CustomRace CatchUp option.
    const int bin=std::bit_cast<int>(data.Number(*event,0x88a7e3beu));
    settings_.band=bin<0x22?0:bin>=0x43?2:1;
    state_.input=rating;
    state_.integralGain=Float(data.Number(*event,0x4545ab74u));
    state_.derivativeGain=Float(data.Number(*event,0x515aa4e4u));
    const auto factor=data.Text(*event,0x8069b5a9u),divisor=data.Text(*event,0xa18a07bau);
    state_.factor.count=str::numbers::NumberList::Parse(factor.c_str(),state_.factor.samples,11);
    state_.divisor.count=str::numbers::NumberList::Parse(divisor.c_str(),state_.divisor.samples,11);
    if(settings_.curveOverride&&(state_.factor.count==0||state_.divisor.count==0)){
        error="overridden catch-up curves have no real samples";return false;
    }
    error.clear();return true;
}
void NativeRaceCatchUp::Update(NativeRaceCatchUpHistory& history,float elapsed,float ownCompletion,
    float averagePlayerCompletion,float raceLength,bool racing,bool simple,
    bool performanceValid,float performance,float baseSkill){
    history.first_=history.weight_=0;
    if(!racing)return;
    math::WithPrecision([&]<class Real>(){
        const Real advanced=Real(history.phase_)+Real(elapsed);
        volatile float stored=static_cast<float>(advanced);history.phase_=stored;
        if(advanced>1){
            // Tracker+50 returns this racer's RacerInfo. Its +18 is completion,
            // also the argument of ComputeCatchUp's original curve lookup.
            volatile float charge=static_cast<float>((Real(averagePlayerCompletion)-Real(ownCompletion))*Real(raceLength)*Real(.01f));
            if(performanceValid)charge=static_cast<float>(((Real(1)-Real(performance))*Real(.5f)+Real(1))*Real(charge));
            history.error_.Record(Bits(charge),Bits(history.phase_),0,0);
            history.phase_=static_cast<float>(Real(history.phase_)-Real(1));
        }
    });
    race::CatchUpTuning tuning{};
    tuning.scale=history.error_.stepHistory.sum;
    tuning.tier=history.error_.integralHistory.count;
    tuning.perTier=history.error_.integralHistory.sum;
    tuning.base=history.error_.derivativeHistory.mean;
    tuning.spread=Float(history.error_.scaleWord);
    tuning.reach=Float(history.error_.currentSampleWord);
    race::CatchUpSpeed completion{};completion.speed=ownCompletion;
    static constexpr race::CatchUpQueries queries{
        [](const void* p)->unsigned char{return static_cast<const Settings*>(p)->curveOverride;},
        [](const void* p)->unsigned char{return static_cast<const Settings*>(p)->opponentOverride;},
        [](const void* p)->unsigned char{return static_cast<const Settings*>(p)->enabled;},
        [](const void* p){return static_cast<const Settings*>(p)->band;}};
    const race::CatchUpRuntime runtime{mode_,subject_,state_,bands_.data(),queries};
    const CatchUpWeightQueries scales{this,
        [](void* p)->unsigned char{return static_cast<NativeRaceCatchUp*>(p)->raceType_==5;},
        [](void* p,bool positive,unsigned parameter)->math::Calculation{
            auto& self=*static_cast<NativeRaceCatchUp*>(p);
            return (positive?self.positive_.table:self.negative_.table).Sample(Float(parameter));
        }};
    volatile unsigned flag=simple?1u:0u;
    const volatile unsigned parameter=Bits(baseSkill);
    ApplyCatchUp(runtime,completion,tuning,flag,history.first_,history.weight_,parameter,scales);
}
}
