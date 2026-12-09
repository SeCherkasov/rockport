#include "game/frontend/garage/native_car_performance.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/attrib/images/native_driving_attributes.h"
#include "game/car/powertrain/native_drivetrain.h"
#include "game/car/powertrain/drivetrain_shift_points.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/interval.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <limits>
namespace nfs::frontend::native {
namespace {
using Data=attrib::NativeDrivingAttributes;
using Ref=attrib::ReferenceKey;
unsigned Word(std::span<const std::uint8_t> b,unsigned offset=0) {
    unsigned v=0;if(offset<=b.size() && b.size()-offset>=4)std::memcpy(&v,b.data()+offset,4);return v;
}
float Float(std::span<const std::uint8_t> b,unsigned offset=0){return std::bit_cast<float>(Word(b,offset));}
float Field(const Data& d,Ref r,unsigned at){return Float(d.Record(r).bytes,at);}
constexpr float weights[7][3]{{.25f,1.5f,.25f},{0,.5f,0},{.25f,1,.2f},{1,0,.75f},{.5f,0,1},{.25f,0,1.25f},{.25f,0,1.5f}};
std::array<float,7> Fractions(const Data& d) {
    const auto levels=d.UpgradeLevels(),maximum=d.MaximumUpgradeLevels();std::array<float,7> result{};
    math::WithPrecision([&]<class Real> {
        for(unsigned i=0;i<result.size();++i)
            if(maximum[i])result[i]=math::StoreCalculation32(Real(levels[i])/Real(maximum[i]));
    });
    return result;
}
float Value(const Data& d,unsigned key,unsigned index=0) {
    const auto& car=d.Record(Ref::Vehicle);return Float(d.Value(car.owner,car.key,key,index));
}
float Normalize(float v,float low,float high) {
    return math::WithPrecision([&]<class Real>() -> float {
        const auto range=math::RoundCalculation<Real>(math::Calculation(high)-low);
        if(!(range>1e-6f))return 0;
        const auto offset=math::RoundCalculation<Real>(math::Calculation(v)-low);
        const float fraction=math::StoreCalculation32(math::RoundCalculation<Real>(offset/range));
        if(!(fraction<1))return 1;
        return fraction<0?0:fraction;
    });
}
}
bool NativeCarPerformance::Simulate(const Data& d,std::array<float,3>& result) {
    result={};
    return math::WithPrecision([&]<class Real>() -> bool {
        const auto narrow=[](Real v){volatile float f=v;return float(f);};
        car::PowertrainCollection engine{},induction{},transmission{};
        std::array<std::uint8_t,0x100> zero{};
        const auto bind=[&](auto& holder,Ref r){const auto& b=d.Record(r).bytes;holder.base=b.empty()?zero.data():b.data();};
        bind(engine,Ref::Engine);bind(induction,Ref::Induction);bind(transmission,Ref::Transmission);
        const auto& curve=d.Record(Ref::Engine).bytes;
        const unsigned count=Word(curve)>>16;
        if(count<2 || curve.size()<0x60)return false;
        unsigned bestIndex=0;float best=0;
        for(unsigned i=0;i<count;++i)if(Float(curve,8+i*4)>best){best=Float(curve,8+i*4);bestIndex=i;}
        const float idle=Field(d,Ref::Engine,0x5c),red=Field(d,Ref::Engine,0x58);
        float peak=narrow(Real(bestIndex)/Real(count-1)*(Real(Field(d,Ref::Engine,0x54))-idle)+idle);
        peak=std::clamp(peak,idle,red);
        // TireRadius66BF20(front=false) returns a diameter; Fetch halves it.
        const float radius=narrow((Real(Field(d,Ref::Tires,0x2c))*.01f*Field(d,Ref::Tires,0x44)*.002f+
            Real(Field(d,Ref::Tires,0x34))*.0254f)*.5f);
        const float drive=Field(d,Ref::Transmission,0x80);
        const float mass=Field(d,Ref::Vehicle,0x38);
        const unsigned gearCount=Word(d.Record(Ref::Transmission).bytes)>>16;
        if(!(radius>0) || !(drive>0) || !(mass>0) || gearCount<4 || gearCount>12 || !(red>0))return false;
        float shifts[12]{},down[12]{};
        if(!(car::DrivetrainShiftPoints::Compute(&transmission,&engine,&induction,shifts,down,12)&255))return false;
        const unsigned last=gearCount-3;
        const float top=(Word(curve,0x2c)>>16)?narrow(Real(Field(d,Ref::Engine,0x34))*.44703f):0;
        const float idleRad=narrow(Real(idle)*.10471976f),redRad=narrow(Real(red)*.10471976f);
        const float slope=narrow((Real(redRad)-idleRad)/redRad);
        const float perRadius=narrow(Real(1)/radius),perMass=narrow(Real(1)/mass);
        float time=0,speed=0,dt=.125f;unsigned gear=0;
        while(time<120) {
            const float ratio=narrow(Real(drive)*Field(d,Ref::Transmission,8+(gear+2)*4));
            Real rpm=(Real(perRadius)*speed*ratio*slope+idleRad)*9.549296f;
            if(!(rpm<red))rpm=red;if(idle>rpm)rpm=idle;
            float rpmHome=narrow(rpm);if(!gear && !(rpm>peak))rpmHome=peak;
            const float torque=narrow(Real(car::EngineTuning::Torque(&engine,rpmHome)));
            const Real boost=car::EngineTuning::Boost({&engine,&induction,std::bit_cast<unsigned>(rpmHome),0x3f800000u,nullptr,nullptr});
            Real force=(boost+Real(1))*(Real(torque)*1.3558f)*ratio;
            if(time<Field(d,Ref::Nitrous,0x10) && speed>5)force*=Real(Field(d,Ref::Nitrous,4))+1;
            force*=perRadius;const float acceleration=narrow(Real(perMass)*force);
            Real drag=Real(Field(d,Ref::Chassis,0x70))*speed*speed;if(drag<0)drag=-drag;drag*=perMass;
            const Real next=Real(acceleration)*dt+speed-drag*dt;speed=narrow(next);
            if(next>=44.703f && result[0]<=0){result[0]=time;dt=1;}
            if(top>0 && speed>=top)result[1]=top;
            else if(gear==last && (drag>acceleration || rpmHome>=red) && result[1]<=0)result[1]=speed;
            time=narrow(Real(dt)+time);
            if(result[0]>0 && result[1]>0)break;
            if(rpmHome>=shifts[gear+2])gear=std::min(gear+1,last);
        }
        if(gear==last || result[1]<=0)result[1]=speed;
        const auto fractions=Fractions(d);float total=0,column=0;
        for(unsigned i=0;i<7;++i){column=narrow(Real(column)+weights[i][0]);total=narrow(Real(fractions[i])*weights[i][0]+total);}
        if(column>1e-6f)total=narrow(Real(total)/column);
        result[2]=narrow((Real(Value(d,0xaacbe2e7u,1))-Value(d,0xaacbe2e7u))*total+Value(d,0xaacbe2e7u));
        return result[0]>0 && result[1]>0 && std::all_of(result.begin(),result.end(),[](float v){return std::isfinite(v);});
    });
}
bool NativeCarPerformance::Load(const std::filesystem::path& root,std::string& error) {
    Data data;attrib::NativeAttributeImage image;
    if(!image.Load(root/"GLOBAL/attributes.bin","db",error))return false;
    struct Row {unsigned key;std::array<float,3> stock,maximum;};std::vector<Row> rows;
    std::array<float,3> low,high;low.fill(std::numeric_limits<float>::max());high.fill(std::numeric_limits<float>::lowest());
    bool loaded=false;
    for(const auto& c:image.collections) {
        if(c.owner!=0x4a97ec8fu || !image.Range(c.base,0x1c) || !image.Word(c.base+0x18))continue;
        if(!loaded){if(!data.Load(root,c.key,error))continue;loaded=true;}
        else if(!data.SelectVehicle(c.key,error))continue;
        if(!(Value(data,0xaacbe2e7u)<Value(data,0xaacbe2e7u,1)) || !(Value(data,0xaacbe2e7u,1)>0))continue;
        Row row{c.key};if(!Simulate(data,row.stock))continue;
        const auto levels=data.MaximumUpgradeLevels();
        if(!data.ApplyUpgradeLevels(levels,error) || !Simulate(data,row.maximum))row.maximum=row.stock;
        for(unsigned i=0;i<3;++i){low[i]=std::min({low[i],row.stock[i],row.maximum[i]});high[i]=std::max({high[i],row.stock[i],row.maximum[i]});}
        rows.push_back(row);
    }
    if(rows.empty()){error="no native vehicle performance spans";return false;}
    std::unordered_map<unsigned,Bounds> bounds;
    const auto normalize=[&](const auto& raw){return std::array<float,3>{Normalize(raw[1],low[1],high[1]),Normalize(raw[2],low[2],high[2]),1-Normalize(raw[0],low[0],high[0])};};
    for(const auto& row:rows)bounds.emplace(row.key,Bounds{normalize(row.stock),normalize(row.maximum)});
    data_=std::move(data);bounds_=std::move(bounds);error.clear();return true;
}
bool NativeCarPerformance::StartupRatePackage(const NativePlayerCarRide& ride,
        const std::array<float,3>& rate,std::array<unsigned,8>& output,
        std::array<float,7>& shares,std::string& error){
    const auto found=bounds_.find(ride.physicsKey);
    if(found==bounds_.end()){error="maximum startup rate has no normalized vehicle span";return false;}
    auto& data=data_;if(!data.SelectVehicle(ride.physicsKey,error))return false;
    auto package=ride.upgrades;std::array<float,7> blends{};
    std::array<float,3> position;
    // ResolvePositions67C310 consumes acceleration, speed, handling in order.
    for(unsigned component:{2u,0u,1u})position[component]=math::InverseLerp_401ae0(
        rate[component],found->second.low[component],found->second.high[component]);
    const auto maximum=data.MaximumUpgradeLevels();
    for(unsigned slot=0;slot<7;++slot){
        const float share=math::WithPrecision([&]<class Real>{
            if(slot==1)return position[1];
            if(slot>=5)return position[2];
            const unsigned first=slot==0||slot==2?1:0,second=slot==0||slot==2?0:2;
            return math::StoreCalculation32((Real(position[first])+position[second])*.5f);
        });
        if(!(share>0)||!maximum[slot])continue;
        blends[slot]=std::min(share,1.f);
        const float level=math::WithPrecision([&]<class Real>{
            return math::StoreCalculation32(Real(maximum[slot])*Real(blends[slot]));
        });
        package[slot]=unsigned(std::ceil(level));
    }
    output=package;shares=blends;error.clear();return true;
}
bool NativeCarPerformance::Read(const NativePlayerCarRide& ride,std::array<float,3>& result,std::string& error) {
    result={};auto found=bounds_.find(ride.physicsKey);
    if(found==bounds_.end()){error="missing native vehicle performance span";return false;}
    // SelectVehicle clears the previous car's upgrades and overrides while
    // retaining the attribute image already used to normalize the catalog.
    auto& data=data_;if(!data.SelectVehicle(ride.physicsKey,error))return false;
    if(ride.hasUpgradePackage && !data.ApplyUpgradeLevels(ride.upgrades,error))return false;
    const auto fractions=Fractions(data);auto low=found->second.low,high=found->second.high;
    const unsigned flags=data.UpgradeMask();
    return math::WithPrecision([&]<class Real>() {
        for(unsigned component=0;component<3;++component){
            float column=0,installed=0,output=0;
            const auto narrow=[](Real v){volatile float f=v;return float(f);};
            for(unsigned slot=0;slot<7;++slot){column=narrow(Real(column)+weights[slot][component]);if(flags&(1u<<slot))installed=narrow(Real(installed)+weights[slot][component]);output=narrow(Real(fractions[slot])*weights[slot][component]+output);}
            if(column>1e-6f)output=narrow(Real(output)/column);
            if(column>1e-6f){const Real share=Real(installed)/column;
                const Real adjustedHigh=(Real(1)-high[component])*share+high[component];high[component]=narrow(adjustedHigh);
                low[component]=narrow((adjustedHigh-low[component])*share*.33f+low[component]);
                const Real adjusted=output*(share*.33f+Real(1));output=narrow(adjusted>1?Real(1):adjusted);
            }
            result[component]=narrow((Real(high[component])-low[component])*output+low[component]);
        }
        error.clear();return true;
    });
}
}
