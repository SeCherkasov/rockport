#include "game/ai/racing/native_race_steering.h"
#include "game/ai/racing/native_race_driver.h"
#include "game/ai/controllers/pid_decisions.h"
#include "game/ai/controllers/pid_error.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/sampling/sample_table.h"
#include "game/math/scalar/inverse_trigonometry.h"
#include "game/math/scalar/turn_units.h"
#include "game/math/vectors/vector_normalization.h"
#include "game/time/published_clock_ticks.h"
#include <algorithm>
#include <bit>
#include <cmath>

namespace nfs::ai {
namespace {
unsigned Bits(float value) {return std::bit_cast<unsigned>(value);}
float Float(unsigned value) {return std::bit_cast<float>(value);}
float Store(math::Calculation value) {volatile float result=static_cast<float>(value);return result;}
constexpr unsigned gainWords[3][10]{
    {0x3ea7ef9e,0x3e6147ae,0x3e178d50,0x3deb851f,0x3db851ec,0x3d978d50,0x3d6978d5,0x3d48b439,0x3d3020c5,0x3d23d70a},
    {0,0x3d9b4c3c,0x3d9b4c3c,0x3d973216,0x3d776923,0x3d406e1a,0x3d406e1a,0x3d24f00f,0x3d24f00f,0x3d24f00f},
    {0x3e570a3d,0x3e79db23,0x3e88b439,0x3e947ae1,0x3e9c28f6,0x3ea45a1d,0x3ea7ef9e,0x3eac0831,0x3eae978d,0x3eb020c5}};
// SteeringGraphs::InitializeSpan8842E0: algorithmic response, keyed by degrees.
constexpr float spanPoints[]{0,0,3,-1,6,-0x1.066666p+1f,9,-3.5f,
    12,-0x1.3c28f6p+2f,15,-0x1.88f5c2p+2f,18,-0x1.d66666p+2f,
    21,-0x1.11999ap+3f,24,-0x1.2cccccp+3f,27,-10};
}
struct NativeRaceSteering::State {
    PidError heading{},course{};
    math::AverageWindow history[3]{},response{};
    math::AverageWindow* channels[3]{&history[0],&history[1],&history[2]};
    PidTermBounds bounds[3]{{-99999,99999},{-99999,99999},{-99999,99999}};
    // 43ADA0's special branch is human drag (PVehicle mode1,class0).
    // These nonhuman ordinary race cars use its mode0,class1 branch.
    PidTermState limits[3]{{Bits(.4f),Bits(1.f)},{Bits(.01f),Bits(.1f)},{Bits(.1f),Bits(.4f)}};
    float gains[3]{},terms[3]{};
    unsigned period=Bits(.1f),thresholds[3]{Bits(.01f),Bits(.01f),Bits(.01f)};
    unsigned weights[3]{0x3727c5ac,0x3727c5ac,0x3727c5ac},denominator=Bits(1),previous=0;
    State() {
        const unsigned capacity=5,scale=Bits(30),duration=Bits(.1f);
        heading.Initialize(5,capacity,scale);course.Initialize(5,capacity,scale);
        for(auto& window:history)window.Initialize(duration,Bits(45));
        response.Initialize(duration,Bits(45));
    }
    ~State() {
        response.Destroy();for(auto& window:history)window.Destroy();
        course.Destroy();heading.Destroy();
    }
    AdaptivePidView View() {
        return {this,[](void*){return int(copy::publishedWorldClockTicks);},
            [](void*){return 0u;},
            [](void* p,int term)->math::Calculation {return static_cast<State*>(p)->terms[term];},
            period,thresholds,weights,denominator,limits,gains,channels,previous,response,bounds};
    }
};
NativeRaceSteering::NativeRaceSteering():state_(std::make_unique<State>()){}
NativeRaceSteering::~NativeRaceSteering()=default;
void NativeRaceSteering::SetHumanDrag(bool enabled) {
    // AIVehiclePid43ADA0's mode1/class0 branch uses the human drag bounds.
    // Ordinary race drivers retain their original bounds and histories.
    const PidTermState human[3]{{Bits(.6f),Bits(1.2f)},{Bits(.05f),Bits(.5f)},{Bits(.02f),Bits(.6f)}};
    const PidTermState racer[3]{{Bits(.4f),Bits(1.f)},{Bits(.01f),Bits(.1f)},{Bits(.1f),Bits(.4f)}};
    std::copy_n(enabled?human:racer,3,state_->limits);
}
// AIVehiclePid::UpdateSteering42A390, using the accepted native PID kernels.
float NativeRaceSteering::Update(float elapsed,const NativeRaceDriverBody& body,
    const NativeRaceDriverTarget& target,float targetSpeed,float steeringPeriod,
    const car::NativeDrivingVehicle& vehicle) {
    if(targetSpeed==0&&body.speed<1)return 0;
    auto& s=*state_;
    return math::WithPrecision([&]<class Real>() {
        float toward[3]{Store(Real(target.position[0])-Real(body.matrix[12])),0,
                        Store(Real(target.position[2])-Real(body.matrix[14]))};
        float forward[3]{body.matrix[8],0,body.matrix[10]};
        math::NormaliseIntoGated(toward,toward);math::NormaliseIntoGated(forward,forward);
        float velocity[3]{vehicle.State().velocity[0],0,vehicle.State().velocity[2]};
        if(body.speed>.01f)math::NormaliseIntoGated(velocity,velocity);
        const float weight=std::clamp(body.speed,0.f,1.f);
        const float forwardWeight=Store(Real(1)-Real(weight));
        float blend[3];for(unsigned i=0;i<3;++i)
            blend[i]=Store(Real(velocity[i])*Real(weight)+Real(Store(Real(forward[i])*Real(forwardWeight))));
        math::NormaliseIntoGated(blend,blend);
        const float headingCross=Store(Real(forward[2])*Real(toward[0])-Real(forward[0])*Real(toward[2]));
        const float courseCross=Store(Real(blend[2])*Real(toward[0])-Real(blend[0])*Real(toward[2]));
        s.heading.Record(Bits(Store(math::ArcSine(std::clamp(headingCross,-1.f,1.f)))),Bits(elapsed),0,0);
        s.course.Record(Bits(Store(math::ArcSine(std::clamp(courseCross,-1.f,1.f)))),Bits(elapsed),0,0);
        s.terms[0]=Float(s.heading.currentSampleWord);
        s.terms[1]=std::clamp(Store(s.heading.Integral()),-.5f,.5f);
        s.terms[2]=std::clamp(s.heading.derivativeHistory.mean,-10.f,10.f);
        const float signedDerivative=!(Real(s.terms[2])*Real(s.terms[1])>=0)?
            -std::fabs(s.terms[2]):std::fabs(s.terms[2]);
        constexpr float degrees=57.295776f; // sharedDegreesPerRadian890974.
        const float key=Store(std::fabs(Real(s.terms[0])*Real(degrees)));
        const float wanted=Store(math::InterpolateKeyedValues(spanPoints,10,key));
        const float from=Store(Real(signedDerivative)*Real(degrees));
        volatile unsigned packet[]{Bits(wanted),Bits(from),Bits(elapsed),0xc7c34f80};
        AdaptPidSpan(s.View(),packet);
        if(body.speed<10.f) {
            for(unsigned i=0;i<3;++i) {
                const unsigned tableIndex=i==0?0:i==1?2:1; // 42A390 writes58/5c/60.
                float samples[10];for(unsigned j=0;j<10;++j)samples[j]=Float(gainWords[tableIndex][j]);
                const math::SampleTable table{10,0,160,.05625f,samples};
                s.gains[i]=Store(table.Sample(body.speed));
            }
        }
        const float angle=Store(CalculatePidOutput(s.View())/(Real(steeringPeriod)*Real(math::turnUnits.radiansPerTurn)));
        float result=angle;
        if(vehicle.IsReversing())result=body.signedSpeed<0?(angle<0?1.f:-1.f):0.f;
        return std::clamp(result,-1.f,1.f);
    });
}
}
