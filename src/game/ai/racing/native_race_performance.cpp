#include "game/ai/racing/native_race_performance.h"
#include "game/attrib/images/native_driving_attributes.h"
#include "game/car/powertrain/engine_drivetrain.h"
#include "game/car/powertrain/powertrain_rating_services.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/scalar/interval.h"
#include "game/math/sampling/sample_table.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>

namespace nfs::ai {
namespace {
template<class T> T Read(const std::vector<std::uint8_t>& bytes,unsigned offset) {
    T value{};if(offset+sizeof value<=bytes.size())std::memcpy(&value,bytes.data()+offset,sizeof value);return value;
}
float Store(math::Calculation value) {volatile float narrow=static_cast<float>(value);return narrow;}
struct Predictor {
    const std::vector<std::uint8_t>& engine;
    const std::vector<std::uint8_t>& induction;
    const std::vector<std::uint8_t>& transmission;
    car::PowertrainCollection engineHandle{},inductionHandle{};
    Predictor(const std::vector<std::uint8_t>& e,const std::vector<std::uint8_t>& i,
              const std::vector<std::uint8_t>& t):engine(e),induction(i),transmission(t) {
        engineHandle.base=e.data();inductionHandle.base=i.data();
    }
    math::Calculation Boost(float rpm) const {
        return car::EngineTuning::Boost({&engineHandle,&inductionHandle,std::bit_cast<unsigned>(rpm),
                                        0x3f800000u,nullptr,nullptr});
    }
    // AverageWeightedSamples 673120 borrows the existing 66C180 peak owner.
    // Its binary32 weights, cursor and accumulated samples remain local.
    math::Calculation Torque() const {
        return math::WithPrecision([&]<class Real>() -> math::Calculation {
            const unsigned count=Read<unsigned short>(engine,2);
            if(count<=1)return 0;
            const float first=Read<float>(engine,0x5c),last=Read<float>(engine,0x54);
            const float limit=Read<float>(engine,0x58);
            float end=first;
            if(!(car::PeakInductedTorque(&engineHandle,&inductionHandle,&end)>0))return 0;
            const float step=Store((Real(last)-Real(first))/Real(count-1));
            const float scale=Read<float>(transmission,0x6c);
            float cursor=first,total=0,samples=0;
            for(unsigned i=0;i<count;++i) {
                if(cursor>=end) {
                    const float weight=Store((Real(1)-Real(math::InverseLerp_401ae0(cursor,first,end)))*Real(scale)+Real(1));
                    total=Store((Real(Boost(cursor))+Real(1))*Real(Read<float>(engine,8+i*4))*Real(weight)+Real(total));
                    samples=Store(Real(samples)+Real(1));
                }
                const Real advanced=Real(step)+Real(cursor);cursor=Store(advanced);
                if(advanced>=Real(limit))break;
            }
            return samples>0?Real(total)/Real(samples):Real(0);
        });
    }
};
}
bool NativeRacePerformance::Initialize(const attrib::NativeDrivingAttributes& attributes,std::string& error) {
    using attrib::ReferenceKey;
    const auto& engine=attributes.Record(ReferenceKey::Engine).bytes;
    const auto& induction=attributes.Record(ReferenceKey::Induction).bytes;
    const auto& transmission=attributes.Record(ReferenceKey::Transmission).bytes;
    const auto& tires=attributes.Record(ReferenceKey::Tires).bytes;
    const auto& chassis=attributes.Record(ReferenceKey::Chassis).bytes;
    const auto& vehicle=attributes.Record(ReferenceKey::Vehicle).bytes;
    if(engine.size()<0x60||induction.empty()||transmission.size()<0x84||tires.size()<0x48||
       chassis.size()<0x74||vehicle.size()<0x3c) {error="acceleration predictor has incomplete installed part records";return false;}
    const unsigned count=Read<unsigned short>(transmission,2),torqueCount=Read<unsigned short>(engine,2);
    if(count<=2||count>12||8+count*4>transmission.size()||0x48+count*4>transmission.size()||
       torqueCount<=1||8+torqueCount*4>engine.size()) {
        error="acceleration predictor has unsupported original gear/torque array layout";return false;
    }
    const Predictor predictor(engine,induction,transmission);
    const bool valid=math::WithPrecision([&]<class Real>() {
        const Real torqueWide=Real(predictor.Torque())*Real(1.3558f);
        const float torque=Store(torqueWide);
        const Real rateWide=((Real(Read<float>(tires,0x2c))*Real(.01f)*Real(Read<float>(tires,0x44))*Real(.002f))+
                            Real(Read<float>(tires,0x34))*Real(.0254f))*Real(.5f);
        const float rate=Store(rateWide),mass=Read<float>(vehicle,0x38);
        if(!(torqueWide>0)||!(rateWide>Real(.000001f))||!(mass>0))return false;
        const float inverse=Store(Real(1)/Real(rate)),finalDrive=Read<float>(transmission,0x80);
        float pairs[10][2]{};unsigned used=0;float carriedResponse=0,carriedSpeed=0;peak_=0;
        for(unsigned i=2;i<count;++i) {
            const float geared=Store(Real(finalDrive)*Real(Read<float>(transmission,8+i*4)));
            if(!(geared>0))return false;
            const unsigned boostCount=Read<unsigned short>(transmission,0x42);
            const float boost=i<boostCount?Read<float>(transmission,0x48+i*4):0.f;
            const float scaled=Store(Real(inverse)*((Real(geared)*Real(boost))*Real(torque)));
            const Real speed=(Real(Read<float>(engine,0x58))/Real(geared))*Real(rate)*Real(.10471976f);
            const Real response=(Real(scaled)-(speed*Real(Read<float>(chassis,0x70)))*speed)/Real(mass);
            Real value=speed,current=response;
            if(response<=0) {
                if(!(carriedResponse>0))break;
                const Real fraction=Real(1)-Real(carriedResponse)/(Real(carriedResponse)-response);
                value=(speed-Real(carriedSpeed))*fraction+Real(carriedSpeed);current=0;
            }
            peak_=Store(Real(peak_)>value?Real(peak_):value);
            pairs[used][0]=Store(value);pairs[used++][1]=Store(current);
            carriedResponse=Store(current);carriedSpeed=Store(value);
        }
        if(!used||!(peak_>0)||!std::isfinite(peak_))return false;
        const float step=Store(Real(peak_)/Real(samples_.size()-1));
        for(unsigned i=0;i<samples_.size();++i) {
            const float key=Store(Real(i)*Real(step));
            samples_[i]=Store(math::InterpolateKeyedValues(&pairs[0][0],used,key));
            if(!std::isfinite(samples_[i]))return false;
        }
        return true;
    });
    if(!valid) {error="original acceleration predictor cannot produce a positive installed-vehicle curve";return false;}
    error.clear();return true;
}
float NativeRacePerformance::Acceleration(float speed) const {
    if(!(peak_>0))return 0;
    const float step=Store(math::Calculation(9)/peak_);
    const math::SampleTable table{10,0,peak_,step,samples_.data()};
    return Store(table.Sample(std::fabs(speed)));
}
}
