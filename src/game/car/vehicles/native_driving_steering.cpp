#include "platform/game_directory.h"
#include "game/car/vehicles/native_driving_steering.h"
#include "game/attrib/images/native_driving_attributes.h"
#include "game/car/physics/rigidbody.h"
#include "game/math/legacy/racer_tyre_response.h"
#include <bit>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <vector>

namespace nfs::car {
namespace {
float Read(std::span<const std::uint8_t> bytes,unsigned offset) {
    float value=0;if(offset+4<=bytes.size())std::memcpy(&value,bytes.data()+offset,4);return value;
}
struct Curve {
    std::vector<float> values;
    math::SampleTable table{};
};
struct PointCurve {
    std::vector<math::ParameterGraphPoint> values;
    math::ParameterGraph graph{};
};
bool LoadCurves(const std::filesystem::path& file,std::unordered_map<std::string,Curve>& curves,
                std::unordered_map<std::string,PointCurve>& points,std::string& error) {
    std::ifstream input(file);if(!input){error="cannot open native driving tuning: "+file.string();return false;}
    std::string line;
    while(std::getline(input,line)) {
        std::istringstream row(line);std::string kind,name;if(!(row>>kind)||kind.starts_with('#'))continue;
        unsigned count;if(!(row>>name>>count)||count<2||count>256){error="invalid native driving curve header";return false;}
        if(kind=="table") {
            if(curves.contains(name)){error="duplicate native driving table";return false;}
            auto& curve=curves[name];std::string start,span,step;
            if(!(row>>start>>span>>step)){error="truncated native driving table";return false;}
            char* end=nullptr;
            curve.table.start=std::strtof(start.c_str(),&end);if(!end||*end){error="invalid driving table start";return false;}
            curve.table.span=std::strtof(span.c_str(),&end);if(!end||*end){error="invalid driving table span";return false;}
            curve.table.step=std::strtof(step.c_str(),&end);if(!end||*end){error="invalid driving table step";return false;}
            if(!std::isfinite(curve.table.start)||!std::isfinite(curve.table.span)||!std::isfinite(curve.table.step)||curve.table.step<=0){error="nonfinite driving table range";return false;}
            curve.values.resize(count);
            for(auto& value:curve.values){unsigned word;if(!(row>>std::hex>>word)){error="truncated driving table samples";return false;}value=std::bit_cast<float>(word);if(!std::isfinite(value)){error="nonfinite driving table sample";return false;}}
            curve.table.count=int(count);curve.table.values=curve.values.data();
        } else if(kind=="points") {
            if(points.contains(name)){error="duplicate native driving point curve";return false;}
            auto& curve=points[name];curve.values.resize(count);
            for(auto& value:curve.values){unsigned place,amount;if(!(row>>std::hex>>place>>amount)){error="truncated driving graph points";return false;}value={std::bit_cast<float>(place),std::bit_cast<float>(amount)};}
            curve.graph.points=curve.values.data();curve.graph.count=int(count);
        } else {error="unknown native driving curve record";return false;}
    }
    return true;
}
}
struct NativeDrivingSteering::Impl {
    RacerSteeringContext context;
    RigidBody& rigidBody;
    RacerSteeringBody body;
    std::array<std::array<unsigned,0x60>,4>& wheels;
    RacerSteeringAttributes attributes{};
    AckermanAxle axle{};
    std::vector<float> yawLimits;
    std::vector<std::uint8_t> transmission;
    std::unordered_map<std::string,Curve> curves;
    std::unordered_map<std::string,PointCurve> points;
    float rangeBoost=1.45f,minimumTraction=.5f,recovery=1,decay=20,handbrakeYaw=.3f,handbrakeSpeed=80;
    RacerSteeringGlobals globals{rangeBoost,minimumTraction,recovery,decay,handbrakeYaw,handbrakeSpeed};
    float lowPosition=0,lowShape=0,highPosition=30,cap=.35f,highShape=1,gate=.5f,magnitude=20;
    RacerShapedOffsetTuning shaping{lowPosition,lowShape,highPosition,cap,highShape,gate,magnitude};
    float defaultYawLimit=0,strengthFloor=.5f,steeringLimit=.5f,idleLimit=1,idleSpeed=20;
    unsigned reload=0x40000000u;int cycles=6;
    std::unique_ptr<BurnoutTuning> burnout;
    volatile int driftMode=0;
    float dampingScratch=0;
    std::unique_ptr<RacerDriftView> drift;
    void* breakerOwner=nullptr;
    void(*breakerCharge)(void*,float)=nullptr;
    bool windows=false;
    float driveScale=4,brakeScale=10,gripGate=std::bit_cast<float>(0x3ee4e11eu),responseRate=10,pivotScale=2,lockTorqueScale=1.2f,lockSpeedScale=100;
    // StartPlatform (6E69F0) publishes 8F9220 through 8F8AA8. Its +8
    // multiplier is 1; -2 at 8F8A98 belongs to the pre-startup placeholder.
    int lateralMultiplier=1;
    DrivingControls controls{};
    struct Driver {const RacerSteeringDriverTable* table;};
    struct Player {const RacerSteeringPlayerTable* table;Driver* driver;std::array<unsigned char,0x13> settings{};};
    struct Owner {const RacerSteeringOwnerTable* table;Player* player;};
    struct Input {const RacerSteeringInputTable* table;bool human=true;};
    struct Tuning {const RacerSteeringVehicleTable* table;const float* values=nullptr;};
    inline static const RacerSteeringDriverTable driverTable{[](void*)->unsigned char{return 1;},[](void*){return 0;}};
    inline static const RacerSteeringPlayerTable playerTable{
        [](void* p)->void*{return static_cast<Player*>(p)->driver;},[](void* p)->void*{return static_cast<Player*>(p)->settings.data();}};
    inline static const RacerSteeringOwnerTable ownerTable{[](void* p)->void*{return static_cast<Owner*>(p)->player;}};
    inline static const RacerSteeringInputTable inputTable{[](void* p)->unsigned char{return static_cast<Input*>(p)->human;}};
    inline static const RacerSteeringVehicleTable tuningTable{[](void* source)->RacerWheelTuning*{
        return reinterpret_cast<RacerWheelTuning*>(const_cast<float*>(static_cast<Tuning*>(source)->values));
    }};
    Driver driver{&driverTable};Player player{&playerTable,&driver};Owner owner{&ownerTable,&player};Input input{&inputTable};Tuning tuning{&tuningTable};
    Impl(RigidBody& rb,std::array<std::array<unsigned,0x60>,4>& w):rigidBody(rb),body(rb),wheels(w) {player.settings[0x12]=1;}
    ~Impl(){if(windows){context.rateWindow.Destroy();context.demandWindow.Destroy();}}
};
NativeDrivingSteering::NativeDrivingSteering(RigidBody& rb,std::array<std::array<unsigned,0x60>,4>& wheels):impl_(std::make_unique<Impl>(rb,wheels)) {}
NativeDrivingSteering::~NativeDrivingSteering()=default;
RacerSteeringContext& NativeDrivingSteering::Context(){return impl_->context;}
void NativeDrivingSteering::SetPlayerSettings(bool stabilityControl){impl_->player.settings[0x12]=stabilityControl?1:0;}
void NativeDrivingSteering::SetHumanDriver(bool human){impl_->input.human=human;}
void NativeDrivingSteering::SetTunings(const float* values){impl_->tuning.values=values;}
void NativeDrivingSteering::SetControls(const DrivingControls& controls) {
    impl_->controls=controls;
    // Controls enter through the owning ChassisState. The publication adapter
    // identifies a live human driver, as the original player interface does.
}
void NativeDrivingSteering::ConfigureTyre(math::RacerTyreContext& tyre) const {
    auto& self=*impl_;
    tyre.driveScale=&self.driveScale;tyre.brakeScale=&self.brakeScale;tyre.gripGate=&self.gripGate;
    tyre.responseRate=&self.responseRate;tyre.pivotScale=&self.pivotScale;
    tyre.lockTorqueScale=&self.lockTorqueScale;tyre.lockSpeedScale=&self.lockSpeedScale;
    tyre.lateralCurves=math::RacerTyreLateralCurves();tyre.lateralMultiplier=&self.lateralMultiplier;
}
void NativeDrivingSteering::BindGameBreakerCharge(void* owner,void(*charge)(void*,float)) {
    impl_->breakerOwner=owner;impl_->breakerCharge=charge;
}
bool NativeDrivingSteering::Initialize(const attrib::NativeDrivingAttributes& source,std::string& error) {
    auto& self=*impl_;auto& context=self.context;
    if(self.windows){error="native driving steering is already initialized";return false;}
    if(!LoadCurves(::nfs::platform::BundledAssetPath("manifests/driving-tuning.txt"),self.curves,self.points,error))return false;
    constexpr const char* graphNames[]{"range","alternate","speed","demand","human-demand","rate","human-rate"};
    for(unsigned i=0;i<7;++i){auto found=self.curves.find(graphNames[i]);if(found==self.curves.end()){error="missing native driving steering curve";return false;}context.graphs[i]=&found->second.table;}
    for(auto name:{"collision","burnout","damping"})if(!self.points.contains(name)){error=std::string("missing driving point curve: ")+name;return false;}
    if(!self.curves.contains("friction")){error="missing driving drift friction curve";return false;}
    const auto& tires=source.Record(attrib::ReferenceKey::Tires).bytes;
    const auto& chassis=source.Record(attrib::ReferenceKey::Chassis).bytes;
    self.transmission=source.Record(attrib::ReferenceKey::Transmission).bytes;
    if(tires.size()<0x4c||chassis.size()<sizeof self.axle||self.transmission.size()<0x84){error="truncated steering attribute base";return false;}
    unsigned array[2];std::memcpy(array,tires.data(),8);
    const unsigned count=array[0]>>16,stride=array[1]&65535,offset=8+((array[1]&0x80000000u)?8:0);
    if(stride!=4||offset+std::size_t(count)*4>tires.size()){error="invalid steering yaw array";return false;}
    self.yawLimits.resize(count);if(count)std::memcpy(self.yawLimits.data(),tires.data()+offset,count*4);
    self.attributes.yawLimits=self.yawLimits;self.attributes.range=Read(tires,0x48);
    std::memcpy(&self.axle,chassis.data(),sizeof self.axle);
    if(self.axle.spread<=0||self.axle.base<=0){error="invalid native steering axle dimensions";return false;}
    context.owner=&self.owner;context.wheelTuningSource=&self.tuning;context.unkInterface_f4=&self.input;
    context.unkInterface_e8=self.body.Interface();context.unkInterface_f0=nullptr;
    context.steeringAttributes=&self.attributes;context.transmissionRecord=self.transmission.data();
    context.globals=&self.globals;context.shaping=&self.shaping;context.axle=&self.axle;
    context.defaultYawLimit=&self.defaultYawLimit;context.collisionGraph=&self.points.at("collision").graph;
    for(unsigned i=0;i<4;++i)context.wheels[i]=self.wheels[i].data();
    context.yawTractionControl.value=1;
    context.steeringRange.value=45;context.rememberedRange=45;
    self.burnout=std::make_unique<BurnoutTuning>(BurnoutTuning{self.points.at("burnout").graph,self.strengthFloor,self.steeringLimit,self.idleLimit,self.idleSpeed,self.reload,self.cycles});
    context.burnoutTuning=self.burnout.get();context.burnout.amplitude=1;
    self.drift=std::make_unique<RacerDriftView>(RacerDriftView{
        self.driftMode,context.driftFraction.value,context.driftCharge.value,context.smoothedDemand,
        context.wallSteerGate,context.wheels,self.points.at("damping").graph,self.dampingScratch,self.curves.at("friction").table,
        &self,[](void* p)->void*{auto& s=*static_cast<Impl*>(p);return s.breakerOwner&&s.breakerCharge?p:nullptr;},
        [](void* p,float charge){auto& s=*static_cast<Impl*>(p);s.breakerCharge(s.breakerOwner,charge);},
        [](void* p,const float* torque){auto& s=*static_cast<Impl*>(p);reinterpret_cast<RigidBodyDynamics*>(&s.rigidBody.motionTable)->AddTorque(torque);}});
    context.drift=self.drift.get();
    const unsigned duration=0x3f0ccccdu,rateDuration=0x3e19999au;
    context.demandWindow.Initialize(duration,0x42700000u);
    try {context.rateWindow.Initialize(rateDuration,0x42700000u);}catch(...){context.demandWindow.Destroy();throw;}
    self.windows=true;context.demandWindow.Reset(0);context.rateWindow.Reset(0);
    return true;
}
}
