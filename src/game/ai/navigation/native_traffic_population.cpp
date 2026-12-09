#include "game/ai/navigation/native_traffic_population.h"
#include "game/ai/racing/native_race_driver.h"
#include "game/ai/racing/native_race_steering.h"
#include "game/ai/racing/native_race_navigation.h"
#include "game/ai/vehicles/pedal_control.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/car/parts/native_car_part_resolver.h"
#include "game/world/roads/native_road_network.h"
#include "game/world/roads/road_profile_queries.h"
#include "game/world/collision/world_queries.h"
#include "game/math/sampling/sample_table.h"
#include "game/math/scalar/random.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <functional>

namespace nfs::ai {
namespace {
using Bytes=std::span<const unsigned char>;
unsigned Word(Bytes b,std::size_t p) {unsigned v=0;if(p<=b.size()&&b.size()-p>=4)std::memcpy(&v,b.data()+p,4);return v;}
unsigned Half(Bytes b,std::size_t p) {unsigned short v=0;if(p<=b.size()&&b.size()-p>=2)std::memcpy(&v,b.data()+p,2);return v;}
float Number(Bytes b,std::size_t p) {return std::bit_cast<float>(Word(b,p));}
float DistanceSquared(const float* a,const float* b) {const float x=a[0]-b[0],z=a[2]-b[2];return x*x+z*z;}
unsigned PatternNameHash(std::string_view text) {unsigned value=~0u;for(unsigned char c:text)value=value*33+c;return value;}
constexpr float rateSamples[]{0,.05f,.1f,.125f,.2f,.4f,.6f,1,3,5,8}; // 439BB0.
constexpr float retentionSamples[]{130,120,110,100,90,80,70,60,55,45,40}; // 410B00.
constexpr float retentionSpeedSamples[]{12,10,9,8,7,6.5f,6,5.5f,5,4.5f,4};
constexpr math::SampleTable rate{11,0,1,10,rateSamples};
constexpr math::SampleTable retention{11,0,1,10,retentionSamples};
constexpr math::SampleTable retentionSpeed{11,0,1,10,retentionSpeedSamples};
}
struct NativeTrafficPopulation::Impl {
    struct Zone {unsigned pattern;std::vector<std::array<float,2>> corners;};
    struct PatternVehicle {unsigned key,ceiling,percentage;float share,budget;};
    struct Entry {
        frontend::native::NativePlayerCarRide ride;
        car::NativeDrivingVehicle vehicle;
        world::WRoadNav navigation{};
        world::InlineCookieTrail trail{};
        NativeRaceSteering steering;
        PidError pedalError{};
        car::DrivingControls controls{};
        unsigned target=0,demand=0,previous=0;
        unsigned char reverse=0,turning=0;
        VehicleControlWord* brakeSlot=nullptr;
        float street=0,highway=0;
        float offscreen=0;
        bool visible=false;
        Entry() {pedalError.Initialize(4,4,std::bit_cast<unsigned>(30.f));}
        ~Entry() {pedalError.Destroy();}
        static Entry& Self(void* p) {return *static_cast<Entry*>(p);}
        static void SetBrake(void* p,unsigned v) {Self(p).controls.brake=std::bit_cast<float>(v);}
        void Pedals(float dt) {
            brakeSlot=SetBrake;
            const PidPedalState state{target,reverse,turning,demand,previous};
            const PidPedalSource source{this,
                [](void*)->unsigned{return 2;},[](void*p)->void*{return p;},
                [](void*p,unsigned v){Self(p).controls.throttle=std::bit_cast<float>(v);},SetBrake,
                [](void*p,unsigned v){Self(p).controls.handbrake=std::bit_cast<float>(v);},
                [](void*,unsigned){},[](void*p){return Self(p).vehicle.State().airborne;},
                [](void*p){return Self(p).vehicle.IsReversing();},
                [](void*p)->math::Calculation{return Self(p).vehicle.State().speed;},
                [](void*p){return &Self(p).pedalError;},
                [](void*p)->VehicleControlTail{return {p,&Self(p).brakeSlot};}};
            volatile unsigned step=std::bit_cast<unsigned>(dt);
            UpdatePidPedals(step,state,source,{-0.01f,-0.1f,-0.4f});
        }
    };
    std::filesystem::path root;
    attrib::NativeAttributeAccess attributes;
    frontend::native::NativeCarPartResolver parts;
    world::NativeRoadNetwork roads;
    world::RoadNavigationBindings movement{};
    std::vector<Zone> zones;
    std::vector<PatternVehicle> pattern;
    std::vector<std::unique_ptr<Entry>> entries;
    std::vector<car::NativeDrivingVehicle*> externalVehicles;
    float density=0,retry=0,spawnTime=0,street=0,highway=0;
    unsigned racePattern=0,patternKey=0,cursor=0,revision=0;
    float Random() {return float(math::RandomScaled(1));}
    void Navigator(world::WRoadNav& n) {n={};n.movementBindings=&movement;n.navigationMode=1;n.field_7c=0;n.field_54=1;n.field_2da=0xffff;n.laneType=0;}
    bool ReadPattern(unsigned key,std::vector<PatternVehicle>& next,std::string& error) const {
        const auto* c=attributes.image.Find(0x20d08342u,key);
        if(!c){error="city traffic pattern is absent from attributes";return false;}
        unsigned count=0;attributes.Value(*c,0x94e3c795u,0,&count);
        for(unsigned i=0;i<std::min(count,10u);++i) {
            const auto p=attributes.Value(*c,0x94e3c795u,i);
            if(!attributes.image.Range(p,24)){error="truncated city traffic vehicle entry";return false;}
            const float share=Number(attributes.image.bytes,p+12);
            if(!std::isfinite(share)||share<0){error="invalid city traffic share";return false;}
            next.push_back({attributes.image.Word(p+4),attributes.image.Word(p+16),attributes.image.Word(p+20),share,0});
        }
        return true;
    }
    bool Select(unsigned key,std::string& error) {
        if(key==patternKey)return true;
        std::vector<PatternVehicle> next;
        if(!ReadPattern(key,next,error))return false;
        for(auto& row:next)row.budget=Random()*row.share;
        const auto* c=attributes.image.Find(0x20d08342u,key);
        spawnTime=std::bit_cast<float>(attributes.Number(*c,0xbf2fdb5cu));
        street=std::bit_cast<float>(attributes.Number(*c,0x7c44962fu))*.44704f;
        highway=std::bit_cast<float>(attributes.Number(*c,0x9e404e33u))*.44704f;
        if(!std::isfinite(spawnTime)||spawnTime<0||!std::isfinite(street)||street<=0||!std::isfinite(highway)||highway<=0){error="invalid authored traffic speeds/spawn time";return false;}
        pattern=std::move(next);patternKey=key;return true;
    }
    unsigned ZonePattern(const float* point) const {
        // ChoosePopulationPattern4307C0 publishes observer Z first and -X
        // second, matching the track-path zone coordinate system.
        const float x=point[2],y=-point[0];
        for(const auto& zone:zones) {
            bool inside=false;
            for(std::size_t i=0,j=zone.corners.size()-1;i<zone.corners.size();j=i++) {
                const auto&a=zone.corners[i];const auto&b=zone.corners[j];
                if((a[1]>y)!=(b[1]>y)&&x<(b[0]-a[0])*(y-a[1])/(b[1]-a[1])+a[0])inside=!inside;
            }
            if(inside)return zone.pattern;
        }
        return patternKey;
    }
    bool ResolveRide(unsigned key,frontend::native::NativePlayerCarRide& ride,std::string& error) const {
        const auto* vehicle=attributes.image.Find(0x4a97ec8fu,key);
        if(!vehicle){error="authored traffic pvehicle is absent";return false;}
        ride.physicsKey=key;
        ride.modelName=attributes.image.String(attributes.image.Pointer(vehicle->base+0x1c));
        if(ride.modelName.empty()){error="authored traffic model is absent";return false;}
        for(unsigned i=0;i<ride.parts.size();++i)ride.parts[i]=static_cast<std::int16_t>(parts.Resolve(ride.modelName,i,0));
        return true;
    }
    bool SpawnLane(world::WRoadNav& nav) {
        if(!nav.field_50||nav.segmentIndex<0||unsigned(nav.segmentIndex)>=roads.SegmentCount())return false;
        const auto* segment=roads.Segments().data()+unsigned(nav.segmentIndex)*22;
        const auto flags=segment[10];if((flags&3)||((flags&0x40)&&!nav.segmentEnd))return false;
        world::RoadLaneProfile* profiles[2];world::ResolveRoadProfiles(movement.sampling.road,segment,profiles);
        // 7647B0 selects profile orientation from each packed node index.
        const unsigned end=nav.segmentEnd?1:0;
        const unsigned mirrored=(Half(Bytes(segment,22),10)>>(end?9:10))&1;
        const auto* profile=profiles[end];
        const unsigned forward=end==1;
        const int count=world::RoadLaneProfile::TrafficLaneCount(profile,mirrored^forward);
        if(count<=0)return false;
        const int lane=profile->NthTrafficLane(math::RandomBelow(unsigned(count)),forward,mirrored);
        if(lane<0)return false;
        const float offset=profile->PackedUpper(unsigned(lane))*movement.sampling.road.laneScale(movement.sampling.road.records.context);
        nav.ChangeLanes(std::bit_cast<unsigned>(offset),0);nav.field_2c1=nav.field_2c3=static_cast<signed char>(lane);
        return nav.field_50;
    }
    bool Spawn(const car::DrivingWorld& world,const car::NativeDrivingVehicle& player,std::string& error) {
        if(entries.size()+externalVehicles.size()+1>=20||pattern.empty()||!(retry>spawnTime))return true;
        // FindSpawnPoint437DC0 uses one observer and a fresh relative sample.
        const auto& body=player.State();const float turn=(Random()*2-1)*.125f;
        const float c=std::cos(turn*6.2831853071795864769f),s=std::sin(turn*6.2831853071795864769f);
        float heading[]{body.body[8]*c+body.body[10]*s,body.body[9],body.body[10]*c-body.body[8]*s};
        const float projection=body.velocity[0]*heading[0]+body.velocity[1]*heading[1]+body.velocity[2]*heading[2];
        const float distance=350.f+(Random()*2-1)*50.f+std::max(projection,0.f);
        float position[3];for(unsigned i=0;i<3;++i)position[i]=body.body[12+i]+heading[i]*distance;
        const float bias=std::clamp(projection*.02f,0.f,1.f);
        if(Random()>=1.f-.5f*bias)for(float& value:heading)value=-value;
        world::WRoadNav nav;Navigator(nav);
        world::WRoadNav::InitializeAtPoint(&nav,position,heading,0,1);
        if(!SpawnLane(nav))return true;
        float height;if(!world.scene||!world::WorldHeightAtPoint(*world.scene,nav.position,&height,nullptr))return true;
        // Observer occupancy4109C0 uses 90000, while ordinary vehicles use
        // 400. Road snapping must not pull a spawn inside the observer ring.
        if(DistanceSquared(nav.position,body.body.data()+12)<90000)return true;
        for(const auto& e:entries)if(DistanceSquared(nav.position,e->vehicle.State().body.data()+12)<400)return true;
        for(const auto* vehicle:externalVehicles)
            if(DistanceSquared(nav.position,vehicle->State().body.data()+12)<400)return true;
        PatternVehicle* selected=nullptr;
        for(unsigned attempt=0;attempt<pattern.size();++attempt) {
            auto& item=pattern[cursor++%pattern.size()];
            if(!(item.share>0&&item.budget>item.share))continue;
            const auto count=std::count_if(entries.begin(),entries.end(),[&](const auto&e){return e->ride.physicsKey==item.key;});
            const unsigned allowance=std::max(1u,unsigned((19-externalVehicles.size())*item.percentage/100));
            if((item.ceiling&&unsigned(count)>=item.ceiling)||(item.percentage&&unsigned(count)>=allowance))continue;
            selected=&item;break;
        }
        if(!selected)return true;
        auto entry=std::make_unique<Entry>();
        if(!ResolveRide(selected->key,entry->ride,error))return false;
        car::DrivingPose pose;std::copy_n(nav.position,3,pose.transform.data()+12);
        const float norm=std::hypot(nav.segmentDirection[0],nav.segmentDirection[2]);
        if(!(norm>0))return true;
        const float x=nav.segmentDirection[0]/norm,z=nav.segmentDirection[2]/norm;
        pose.transform[0]=z;pose.transform[2]=-x;pose.transform[8]=x;pose.transform[10]=z;
        const float initial=std::min(street,highway)*.75f;
        for(unsigned i=0;i<3;++i)pose.velocity[i]=pose.transform[8+i]*initial;
        if(!entry->vehicle.Initialize(root,selected->key,pose,error,entry->ride.modelName,{},true))return false;
        entry->vehicle.SetHumanDriver(false);
        // The resident collision selection can change between the broad
        // ground probe and final placement. Reject this candidate and retry.
        if(!entry->vehicle.PlaceOnGround(world,error)){error.clear();return true;}
        entry->navigation=nav;entry->navigation.field_88=entry->vehicle.HalfExtents()[0];
        entry->trail.ring.capacity=32;entry->trail.ring.lastIndex=-1;
        entry->navigation.cookieTrail=&entry->trail.ring;entry->navigation.trailEnabled=1;
        UpdateNativeRaceTrail(entry->navigation,0);
        entry->street=street;entry->highway=highway;
        for(auto& item:pattern)if(item.key==selected->key)item.budget=0;
        entries.push_back(std::move(entry));retry=0;++revision;return true;
    }
};
NativeTrafficPopulation::NativeTrafficPopulation():impl_(std::make_unique<Impl>()){}
NativeTrafficPopulation::~NativeTrafficPopulation()=default;
bool NativeTrafficPopulation::Initialize(const std::filesystem::path& root,float density,std::string& error,unsigned racePattern) {
    if(!std::isfinite(density)||density<0||density>1){error="invalid saved traffic density";return false;}
    auto next=std::make_unique<Impl>();next->root=root;next->density=density;next->racePattern=racePattern;
    if(!next->attributes.image.Load(root/"GLOBAL/attributes.bin","db",error)||!next->roads.LoadFromRoot(root,error)||!next->parts.Load(root,error))return false;
    next->movement=next->roads.Navigation();next->movement.updateTrail=UpdateNativeRaceTrail;
    if(!next->Select(0xeec2271au,error))return false; // AITrafficManager4418D0 initial default.
    const auto bytes=next->roads.TrackChunks();
    std::function<bool(Bytes,unsigned)> scan=[&](Bytes b,unsigned depth) {
        if(depth>12)return false;
        for(std::size_t p=0;p<b.size();) {
            if(b.size()-p<8||Word(b,p+4)>b.size()-p-8)return false;
            const auto id=Word(b,p),length=Word(b,p+4);const auto payload=b.subspan(p+8,length);
            if(id==0x3414au)for(std::size_t q=0;q<payload.size();) {
                const unsigned stride=Half(payload,q+0x42),corners=Half(payload,q+0x40);
                if(stride<0x44||stride>payload.size()-q||corners>(stride-0x44)/8)return false;
                if(Word(payload,q)==9&&corners>=3) {
                    const unsigned hash=Word(payload,q+0x30);
                    for(const auto& collection:next->attributes.image.collections)if(collection.owner==0x20d08342u) {
                        const auto name=next->attributes.image.String(next->attributes.image.Pointer(collection.base));
                        if(PatternNameHash(name)!=hash)continue;
                        Impl::Zone zone{collection.key,{}};
                        for(unsigned i=0;i<corners;++i)zone.corners.push_back({Number(payload,q+0x44+i*8),Number(payload,q+0x48+i*8)});
                        next->zones.push_back(std::move(zone));break;
                    }
                }
                q+=stride;
            }
            if((id&0x80000000u)&&!scan(payload,depth+1))return false;
            p+=8+length;
        }
        return true;
    };
    if(!scan(bytes,0)){error="invalid traffic track zones";return false;}
    impl_=std::move(next);error.clear();return true;
}
void NativeTrafficPopulation::LeaveRace() {
    // PopulationDensity41EC20 returns a base density of one in mode zero.
    // ChoosePopulationPattern4307C0 then uses the observer's traffic zone.
    impl_->density=1.f;
    impl_->racePattern=0;
}
void NativeTrafficPopulation::Flush() {
    // RestartRaceEvent63AFD0 flushes traffic, keeping its loaded population data.
    auto& s=*impl_;s.entries.clear();s.externalVehicles.clear();++s.revision;
}
bool NativeTrafficPopulation::InitialRoster(const float* position,std::vector<frontend::native::NativePlayerCarRide>& rides,std::string& error) const {
    const auto& s=*impl_;
    std::vector<Impl::PatternVehicle> pattern;
    if(!s.ReadPattern(s.racePattern?s.racePattern:s.ZonePattern(position),pattern,error))return false;
    rides.clear();
    for(const auto& item:pattern)if(item.share>0)
        if(!s.ResolveRide(item.key,rides.emplace_back(),error))return false;
    return true;
}
bool NativeTrafficPopulation::ModelEligible(unsigned key) const {
    return std::any_of(impl_->pattern.begin(),impl_->pattern.end(),[&](const auto& item){
        return item.share>0 && item.key==key;
    });
}
bool NativeTrafficPopulation::Step(float dt,const car::DrivingWorld& world,const car::NativeDrivingVehicle& player,std::string& error) {
    auto& s=*impl_;if(!(dt>0)||!std::isfinite(dt)){error="invalid traffic simulation timestep";return false;}
    if(!s.Select(s.racePattern?s.racePattern:s.ZonePattern(player.State().body.data()+12),error))return false;
    const float farthest=retention.Sample(s.density),fastest=retentionSpeed.Sample(s.density);
    std::erase_if(s.entries,[&](const auto&e){
        const auto& body=e->vehicle.State();
        e->offscreen=e->visible?0:e->offscreen+dt;
        // Slot60 is PVehicle::GetOffscreenTime688120. The first table is
        // an elapsed-time bound; distance is the second independent gate.
        const bool remove=e->offscreen>fastest&&DistanceSquared(body.body.data()+12,player.State().body.data()+12)>farthest*farthest;
        if(remove)++s.revision;
        return remove;
    });
    for(auto& owned:s.entries) {
        auto& e=*owned;const auto& state=e.vehicle.State();auto& nav=e.navigation;
        // TrafficNavigation411A70 advances its road target by drift +10+20
        // times the 0..25 speed fraction and this frame's travelled distance.
        const float ahead=10+20*std::clamp(state.speed/25.f,0.f,1.f)+state.speed*dt;
        const float zero[3]{};
        AdvanceNativeRaceLookAhead(nav,state.body.data()+12,zero,ahead);
        NativeRaceDriverBody observed{state.body,state.speed,state.airborne};
        NativeRaceDriverTarget target;std::copy_n(nav.position,3,target.position.begin());
        target.curvature=NativeRaceTrailCurvature(nav,state.body.data()+12,state.body.data()+8);
        const auto* segment=s.roads.Segments().data()+unsigned(nav.segmentIndex)*22;
        world::RoadLaneProfile* profiles[2];world::ResolveRoadProfiles(s.movement.sampling.road,segment,profiles);
        unsigned lanes=0;for(auto*p:profiles){unsigned count=0;for(unsigned i=0;i<p->count;++i)if((Word(Bytes(reinterpret_cast<const unsigned char*>(p),64),4+i*4)&15)==1)++count;lanes=std::max(lanes,count);}
        float speed=lanes>=4?e.highway:e.street;
        // TrafficSpeedLimit411820: ordinary grip .6*9.8, curve cap, and
        // at most two metres/second of acceleration for each elapsed second.
        if(std::abs(target.curvature)>0)speed=std::min(speed,std::sqrt(.6f*9.8f/std::abs(target.curvature)));
        speed=std::min(speed,state.speed+2*dt);
        const auto follow=[&](const car::NativeDrivingVehicle& other) {
            const auto& b=other.State();const float dx=b.body[12]-state.body[12],dz=b.body[14]-state.body[14];
            const float along=dx*state.body[8]+dz*state.body[10],side=dx*state.body[0]+dz*state.body[2];
            const float width=e.vehicle.HalfExtents()[0]+other.HalfExtents()[0];
            const float gap=along-e.vehicle.HalfExtents()[2]-other.HalfExtents()[2];
            const float desired=3+47*std::clamp(state.speed/80.f,0.f,1.f);
            if(along>0&&std::abs(side)<width&&gap<desired)speed=std::min(speed,std::max(gap,0.f)/desired*state.speed);
        };
        follow(player);
        for(const auto& other:s.entries)if(other.get()!=&e)follow(other->vehicle);
        for(const auto* other:s.externalVehicles)follow(*other);
        if(nav.field_2c0)speed=0;
        e.controls={};e.target=std::bit_cast<unsigned>(speed);e.Pedals(dt);
        e.controls.steering=e.steering.Update(dt,observed,target,speed,e.vehicle.Parameters().steeringPeriod,e.vehicle);
        e.vehicle.Step(dt,e.controls,world);
    }
    if(s.density>0) {
        const float increment=rate.Sample(s.density)*dt;
        for(auto& item:s.pattern)item.budget+=increment;
        s.retry+=dt;if(!s.Spawn(world,player,error))return false;
    }
    error.clear();return true;
}
void NativeTrafficPopulation::AppendVehicles(std::vector<car::NativeDrivingVehicle*>& out){for(auto&e:impl_->entries)out.push_back(&e->vehicle);}
unsigned NativeTrafficPopulation::Count()const{return unsigned(impl_->entries.size());}
unsigned NativeTrafficPopulation::Revision()const{return impl_->revision;}
void NativeTrafficPopulation::ObserveVisibility(unsigned i,bool visible){impl_->entries.at(i)->visible=visible;}
void NativeTrafficPopulation::SetExternalVehicles(std::span<car::NativeDrivingVehicle* const> vehicles){impl_->externalVehicles.assign(vehicles.begin(),vehicles.end());}
const frontend::native::NativePlayerCarRide& NativeTrafficPopulation::Ride(unsigned i)const{return impl_->entries.at(i)->ride;}
const car::DrivingState& NativeTrafficPopulation::State(unsigned i)const{return impl_->entries.at(i)->vehicle.State();}
const world::WRoadNav& NativeTrafficPopulation::Navigator(unsigned i)const{return impl_->entries.at(i)->navigation;}
}
