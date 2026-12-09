#include "game/race/session/native_career_spawn.h"
#include "game/attrib/vaults/gameplay_saved_block.h"
#include "core/hash.h"
#include "platform/game_directory.h"
#include <sstream>
#include "game/race/routes/native_race_route.h"
#include "game/ai/racing/native_race_navigation.h"
#include "game/race/events/route_runtime.h"
#include "game/race/events/route_math.h"
#include "game/race/parameters/route_geometry.h"
#include "game/race/events/route_navigation_adapter.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/vectors/vector_normalization.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/car/physics/collision_geometry.h"
#include "game/string/string.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <unordered_map>

namespace nfs::race::native {
namespace {
constexpr unsigned Gameplay=0x5cea9d46u;
template<class T>T Read(const void* p,unsigned offset=0) { T v;std::memcpy(&v,static_cast<const unsigned char*>(p)+offset,sizeof v);return v; }
bool AlreadyWalked(const world::WRoadNav& nav,int segment) {
    // AStarSearch initialization (787EB2) tests the forward cookie trail.
    return ai::NativeRaceTrailContains(nav,static_cast<unsigned>(segment),false);
}
bool Shortcut(void*,unsigned,unsigned&,unsigned&) { return false; }
using Bytes=std::span<const unsigned char>;
struct TrackBarrier { std::array<float,2> first,second;unsigned key; };
bool ReadBarrierChunks(Bytes data,std::vector<TrackBarrier>& barriers,
                       std::unordered_map<unsigned,bool>& kinds,std::string& error,unsigned depth=0) {
    if(depth>12) {error="race barrier chunk nesting exceeds track image";return false;}
    while(!data.empty()) {
        if(data.size()<8) {error="truncated race barrier chunk header";return false;}
        const auto id=Read<unsigned>(data.data()),size=Read<unsigned>(data.data(),4);
        if(size>data.size()-8) {error="truncated race barrier chunk";return false;}
        auto payload=data.subspan(8,size);
        if(id==0x3414du) {
            if(size%24) {error="invalid authored track barrier table";return false;}
            for(unsigned i=0;i<size;i+=24) {
                const auto* p=payload.data()+i;
                TrackBarrier b{{Read<float>(p),Read<float>(p,4)},
                    {Read<float>(p,8),Read<float>(p,12)},Read<unsigned>(p,20)};
                for(auto point:{b.first,b.second})for(float v:point)
                    if(!std::isfinite(v)) {error="non-finite authored track barrier";return false;}
                barriers.push_back(b);
            }
        } else if(id==0x34109u) {
            while(!payload.empty()) {
                if(payload.size()<20) {error="truncated race scenery group";return false;}
                const int count=Read<short>(payload.data(),14);
                const auto bytes=count<0?0:((std::size_t(count)*2+23)&~std::size_t(3));
                if(!bytes||bytes>payload.size()) {error="invalid race scenery group";return false;}
                kinds[Read<unsigned>(payload.data(),8)]=payload[17]!=0;
                payload=payload.subspan(bytes);
            }
        } else if(id&0x80000000u) {
            if(!ReadBarrierChunks(payload,barriers,kinds,error,depth+1))return false;
        }
        data=data.subspan(8+size);
    }
    return true;
}
// SegmentsCrossXY (722980): retain the three explicit binary32 homes.
bool Crosses(const std::array<float,2>& a,const std::array<float,2>& b,
             const std::array<float,2>& c,const std::array<float,2>& d) {
    return math::WithPrecision([&]<class Real>() {
        const float run=math::StoreCalculation32(Real(b[0])-Real(a[0]));
        const Real otherRun=Real(d[0])-Real(c[0]);
        const Real rise=Real(b[1])-Real(a[1]),otherRise=Real(d[1])-Real(c[1]);
        const Real startRise=Real(a[1])-Real(c[1]);
        const Real determinant=otherRise*Real(run)-rise*otherRun;
        if(determinant==Real(0))return false;
        const float across=math::StoreCalculation32(Real(a[0])-Real(c[0]));
        const float inverse=math::StoreCalculation32(Real(1)/determinant);
        const Real along=(otherRun*startRise-otherRise*Real(across))*Real(inverse);
        if(along<Real(0)||along>Real(1))return false;
        const Real other=(startRise*Real(run)-rise*Real(across))*Real(inverse);
        return !(other<Real(0)||other>Real(1));
    });
}
bool ResolveRaceBarriers(world::NativeRoadNetwork& roads,
                         std::span<const NativeRaceBarrier> requests,
                         std::span<const unsigned short> exempt,std::string& error) {
    std::vector<TrackBarrier> all;
    std::unordered_map<unsigned,bool> kinds;
    if(!ReadBarrierChunks(roads.TrackChunks(),all,kinds,error))return false;
    std::unordered_map<unsigned,unsigned short> enabled;
    for(const auto& request:requests) {
        const auto key=str::Hash(request.name.c_str());
        enabled[key]=kinds[key]?0x2000u:0x1000u;
    }
    std::vector<std::pair<TrackBarrier,unsigned short>> active;
    for(const auto& line:all)if(auto i=enabled.find(line.key);i!=enabled.end())active.emplace_back(line,i->second);
    const auto sampling=roads.Navigation().sampling;
    for(unsigned index=0;index<roads.SegmentCount();++index) {
        auto* segment=const_cast<unsigned char*>(roads.Segments().data())+index*22;
        auto flags=static_cast<unsigned short>(Read<unsigned short>(segment,10)&0x4ffbu);
        const auto road=Read<unsigned short>(segment,6);
        if(!active.empty()&&(road==0xffffu||std::find(exempt.begin(),exempt.end(),road)==exempt.end())) {
            // RoadSegmentGeometry::CrossesBarrier (76D7A0) always builds the
            // spline and samples max(4,ceil(packedLength*scale*.1)) chords.
            const auto steps=math::WithPrecision([&]<class Real>() {
                const Real value=Real(Read<unsigned short>(segment,4))*Real(sampling.road.lengthScale(sampling.road.records.context))*Real(.1f);
                return std::max(4,int(std::ceil(value)));
            });
            const float step=math::WithPrecision([&]<class Real>() {return math::StoreCalculation32(Real(1)/Real(steps));});
            math::USpline spline{};world::BuildRoadSpline(sampling,segment,spline);
            std::array<float,2> previous{};
            for(int i=0;i<=steps;++i) {
                float point[4];
                const float t=math::WithPrecision([&]<class Real>() {return math::StoreCalculation32(Real(i)*Real(step));});
                spline.Evaluate(std::bit_cast<unsigned>(t),point);
                const std::array<float,2> current{point[2],-point[0]};
                if(i)for(const auto& [line,mask]:active)
                    if(Crosses(line.first,line.second,current,previous))flags|=mask;
                previous=current;
            }
        }
        std::memcpy(segment+10,&flags,2);
    }
    return true;
}
// RestoreGameplaySections and RestoreGameplaySelections (GManager_LoadGameplayData).
// The career block starts after UserProfile's 16-byte prefix.
bool SavedCareerPlacement(std::span<const std::uint8_t> profile,bool safehouseExit,unsigned& key) {
    if (profile.size() < 0x4010) return false;
    const auto block = profile.subspan(0x10, 0x4000);
    const auto header = Read<attrib::GameplaySavedHeader>(block.data());
    if (header.magic != 0x656d6147u || header.version != 8) return false;
    std::size_t cursor = sizeof(header);
    const auto advance = [&](std::uint64_t bytes) {
        if (bytes > block.size() - cursor) return false;
        cursor += (bytes + 15u) & ~std::uint64_t(15);
        return true;
    };
    for (unsigned i = 0; i < header.states; ++i) {
        if (block.size() - cursor < sizeof(attrib::GameplaySavedState)) return false;
        const auto state = Read<attrib::GameplaySavedState>(block.data() + cursor);
        if (!advance(sizeof(state) + std::uint64_t(state.size))) return false;
    }
    if (!advance(header.timers * 32ull) || !advance(header.milestoneInfo * 16ull) ||
        !advance(header.milestones * 20ull) || !advance(header.speedTraps * 20ull) ||
        !advance((header.counterBits + 7ull) / 8) || !advance(header.binBytes) ||
        !advance(header.words * 4ull) ||
        (safehouseExit && !advance(sizeof(key))) || block.size() - cursor < sizeof(key)) return false;
    // RestoreGameplaySelections stores two keys in separate aligned cells.
    // After Resume Free Roam, ResolveCollectionName5E4CF0 selects GManager+10C.
    key = Read<unsigned>(block.data() + cursor);
    return true;
}
class CollectionGeometry final:public RouteCollection {
    const attrib::NativeAttributeAccess& attributes;
    const attrib::NativeAttributeImage::Collection& collection;
    unsigned zero[3]{};
public:
    CollectionGeometry(const attrib::NativeAttributeAccess& a,const attrib::NativeAttributeImage::Collection& c):attributes(a),collection(c){}
    const void* Attribute(unsigned key,unsigned bytes) override {
        auto p=attributes.Value(collection,key);
        return attributes.image.Range(p,bytes) ? static_cast<const void*>(attributes.image.bytes.data()+p) : zero;
    }
};
}
bool ReadCareerSpawn(const std::filesystem::path& root, std::span<const std::uint8_t> profile,
                     car::DrivingPose& spawn, std::string& error,bool safehouseExit) {
    unsigned key;
    if (!SavedCareerPlacement(profile,safehouseExit,key)) {
        error = "invalid career gameplay placement block";
        return false;
    }
    attrib::NativeAttributeAccess attributes;
    if (!attributes.image.Load(root / "GLOBAL/gameplay.bin", "gpcore", error)) return false;
    auto* collection = attributes.image.Find(Gameplay, key);
    if (!collection) {
        // ResolveCollectionName_5e4cf0 falls back to career_start_<current track>.
        std::ifstream manifest(platform::BundledAssetPath("manifests/race-world.txt"));
        std::string line;
        while (std::getline(manifest, line)) {
            std::istringstream row(line);
            std::string tag, path;
            if (row >> tag >> path && tag == "track") {
                auto name = "career_start_" + std::filesystem::path(path).stem().string();
                for (auto& ch : name) if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
                collection = attributes.image.Find(Gameplay, HashString(name.c_str()));
                break;
            }
        }
    }
    if (!collection || !attributes.image.Range(attributes.Value(*collection, 0x9f743a0eu), 12)) {
        error = "missing career world placement";
        return false;
    }
    // ReadPlaceAndFacing_5e4df0 uses the same axis mapping and turn scale as a race placement.
    CollectionGeometry geometry(attributes, *collection);
    car::DrivingPose pose;
    float forward[3];
    ReadRouteCollectionPosition(geometry, pose.transform.data() + 12);
    ReadRouteCollectionHeading(geometry, 0, forward);
    pose.transform[0] = pose.transform[10] = forward[2];
    pose.transform[2] = -forward[0];
    pose.transform[8] = forward[0];
    if (!std::all_of(pose.transform.begin(), pose.transform.end(),
                     [](float v) { return std::isfinite(v); })) {
        error = "non-finite career world placement";
        return false;
    }
    spawn = pose;
    return true;
}
bool ReadNativeRacePlacement(const attrib::NativeAttributeAccess& attributes_,unsigned key,NativeRacePose& out,std::string& error) {
    const auto* c=attributes_.image.Find(Gameplay,key);
    if(!c) { error="missing authored race placement collection";return false; }
    const auto p=attributes_.Value(*c,0x9f743a0e);
    if(!attributes_.image.Range(p,12)) {error="missing authored race placement position";return false;}
    CollectionGeometry geometry(attributes_,*c);
    ReadRouteCollectionPosition(geometry,out.position.data());
    ReadRouteCollectionHeading(geometry,0,out.forward.data());
    // GameplayTrigger::InitializePlacement: authored (depth,width,height),
    // with height doubled in WTrigger+14 before CheckRigidBody7669F0 halves it.
    const auto dimensions=attributes_.Value(*c,0x6d9e21adu);
    math::WithPrecision([&]<class Real>() {
        if(attributes_.image.Range(dimensions,12)) {
            out.triggerHalfExtents={math::StoreCalculation32(Real(Read<float>(attributes_.image.bytes.data()+dimensions,4))*Real(.5f)),
                Read<float>(attributes_.image.bytes.data()+dimensions,8),
                math::StoreCalculation32(Real(Read<float>(attributes_.image.bytes.data()+dimensions))*Real(.5f))};
        } else {
            const float width=std::bit_cast<float>(attributes_.Number(*c,0x5816c1fcu));
            out.triggerHalfExtents={math::StoreCalculation32(Real(width)*Real(.5f)),50.f,.5f};
        }
    });
    for(unsigned axis=0;axis<3;++axis)
        if(!std::isfinite(out.position[axis])||!std::isfinite(out.forward[axis])) {error="non-finite race placement";return false;}
    return true;
}
bool NativeRaceRoute::Pose(unsigned key,NativeRacePose& out,std::string& error) const {
    return ReadNativeRacePlacement(attributes_,key,out,error);
}
bool NativeVehicleTouchesRaceTrigger(const car::NativeDrivingVehicle& vehicle,const NativeRacePose& point,float elapsed) {
    const auto& body=vehicle.State();float motion[3];
    math::WithPrecision([&]<class Real>(){for(unsigned i=0;i<3;++i)
        motion[i]=math::StoreCalculation32(Real(elapsed)*Real(body.velocity[i]));});
    const float frame[]{point.forward[2],0,-point.forward[0],0,0,1,0,0,
        point.forward[0],0,point.forward[2],0,0,0,0,1};
    constexpr float zero[3]{};
    car::DynamicsCollisionGeometry moving{},trigger{};
    car::DynamicsCollisionGeometry::ConstructEntry(&moving,body.body.data(),body.body.data()+12,
        vehicle.HalfExtents().data(),1,motion);
    car::DynamicsCollisionGeometry::ConstructEntry(&trigger,frame,point.position.data(),point.triggerHalfExtents.data(),1,zero);
    return car::DynamicsCollisionGeometry::FindIntersection(&moving,&trigger,&moving)!=0;
}
void NativeRaceRoute::InitializeNavigator(world::WRoadNav& nav,bool route) const {
    nav={};nav.movementBindings=&movement_;nav.searchBindings=&search_;
    nav.navigationMode=2;nav.field_7c=6;nav.field_54=1;nav.field_2da=0xffff;
    if(route) BindLeg(nav,0);
}
void NativeRaceRoute::BindLeg(world::WRoadNav& nav,unsigned leg) const {
    if(leg>=legs_.size()||legs_[leg].segments.empty()) {
        nav.navigationMode=2;nav.field_2e0=0;nav.pathSegments=nullptr;return;
    }
    nav.navigationMode=3;nav.field_2e0=int(legs_[leg].segments.size());
    nav.pathSegments=legs_[leg].segments.data();
}
namespace {
bool ReadPathEnds(const world::NativeRoadNetwork& roads,std::span<const unsigned short> path,
                  unsigned char end,std::vector<unsigned char>& ends,std::string& error) {
    ends.resize(path.size());
    for(std::size_t j=0;j<path.size();++j) {
        const auto* segment=roads.Segments().data()+path[j]*22;
        if(j) {
            const auto* previous=roads.Segments().data()+path[j-1]*22;
            const auto common=Read<unsigned short>(previous,end*2);
            if(Read<unsigned short>(segment,0)==common)end=1;
            else if(Read<unsigned short>(segment,2)==common)end=0;
            else {error="disconnected directed race path";return false;}
        }
        ends[j]=end;
    }
    return true;
}
// MeasureCheckpointRoute (5FE840) visits the shortcut candidates before
// excluding their slots and selecting the ordinary path for this leg.
class RaceLegNavigation final : public RoadNavigatorRoute {
public:
    RaceLegNavigation(world::WRoadNav& nav,PackedRouteRoads& roads,NativeRaceRouteLeg& leg)
        : RoadNavigatorRoute(nav,roads),nav_(nav),leg_(leg) {}
    unsigned char FirstMarkedSlot() override {
        const auto slot=RoadNavigatorRoute::FirstMarkedSlot();
        if(slot!=0xff){
            auto& path=leg_.shortcuts.emplace_back();
            path.segments=nav_.searchResult.path;
            path.ends.push_back(nav_.segmentEnd);
            path.targetSegment=nav_.field_2da;
            path.targetProgress=nav_.field_2dc;
        }
        return slot;
    }
private:
    world::WRoadNav& nav_;
    NativeRaceRouteLeg& leg_;
};
std::optional<float> ShortcutSection(world::WRoadNav& nav,const NativeRaceRouteLeg& leg,const float* position) {
    for(const auto& path:leg.shortcuts) {
        const auto found=std::find(path.segments.begin(),path.segments.end(),nav.segmentIndex);
        if(found==path.segments.end())continue;
        nav.pathSegments=path.segments.data();
        nav.field_2e0=int(path.segments.size());
        nav.field_2da=path.targetSegment;nav.field_2dc=path.targetProgress;
        nav.navigationMode=3;
        const bool reversed=nav.segmentEnd!=path.ends[found-path.segments.begin()];
        if(reversed)nav.segmentProgress=1-nav.segmentProgress;
        const float remaining=float(nav.GetPathDistanceRemaining());
        if(!(remaining>0))return {};
        // AIVehicle::GetPathDistanceRemaining (4156F0) adds the projection
        // from the body to the seated navigator before RacerInfo reads it.
        float direction[3]{};
        math::NormaliseIntoGated(&nav.field_bc,direction);
        return math::WithPrecision([&]<class Real>(){
            Real dot=0;
            for(int i=2;i>=0;--i){
                const float offset=math::StoreCalculation32(Real(nav.position[i])-Real(position[i]));
                dot+=Real(offset)*Real(reversed?-direction[i]:direction[i]);
            }
            const float measure=math::StoreCalculation32(Real(remaining)+dot);
            return math::StoreCalculation32(Real(leg.length)-Real(measure));
        });
    }
    return {};
}
}
bool NativeRaceRoute::LoadGeometry(const std::filesystem::path& root,const NativeQuickRaceEvent& event,std::string& error) {
    NativeRaceRoute next;
    const auto path=root/"GLOBAL/gameplay.bin";
    if(!next.attributes_.image.Load(path,"gpcore",error))return false;
    for(const auto& vault:{event.binVault,event.vault}) {
        if(vault.empty()) {error="selected race is missing its gameplay vault";return false;}
        attrib::NativeAttributeImage image;
        if(!image.Load(path,vault,error))return false;
        next.attributes_.Append(std::move(image));
    }
    const auto* c=next.attributes_.image.Find(Gameplay,event.collectionKey);
    if(!c) {error="selected race collection is absent from its gameplay vaults";return false;}
    // RaceStatus::ApplyRaceBarriers (5FE330), BarrierName/BarrierHasPrefix:
    // the inherited attribute is an ordered array of relocated string cells.
    unsigned barrierCount=0;
    next.attributes_.Value(*c,0xe244f26bu,0,&barrierCount);
    if(barrierCount>next.attributes_.image.bytes.size()/4) {
        error="invalid authored race barrier count";return false;
    }
    for(unsigned i=0;i<barrierCount;++i) {
        const auto cell=next.attributes_.Value(*c,0xe244f26bu,i);
        if(!next.attributes_.image.Range(cell,4)) {
            error="truncated authored race barrier name cell";return false;
        }
        const auto name=next.attributes_.image.Pointer(cell);
        if(!next.attributes_.image.Range(name,1)) {
            error="missing authored race barrier name relocation";return false;
        }
        const auto begin=next.attributes_.image.bytes.begin()+name;
        const auto end=std::find(begin,next.attributes_.image.bytes.end(),0);
        if(end==next.attributes_.image.bytes.end()) {
            error="unterminated authored race barrier name";return false;
        }
        const bool prefix=begin!=end&&*begin=='*';
        next.barriers_.push_back({std::string(begin+(prefix?1:0),end),prefix});
    }
    unsigned count=0;next.attributes_.Value(*c,0x34aae3fcu,0,&count);
    if(count>16) {error="race route exceeds original eighteen point storage";return false;}
    const unsigned finish=next.attributes_.Number(*c,0xb0a24adcu);
    next.points_.resize(count+1+(finish?1:0));
    if(!next.Pose(next.attributes_.Number(*c,0xe43b2cccu),next.points_.front(),error))return false;
    if(finish&&!next.Pose(finish,next.points_.back(),error))return false;
    for(unsigned i=0;i<count;++i)
        if(!next.Pose(next.attributes_.Number(*c,0x34aae3fcu,i),next.points_[i+1],error))return false;
    for(unsigned i=1;i<next.points_.size();++i)
        for(float extent:next.points_[i].triggerHalfExtents)
            if(!(extent>0)||!std::isfinite(extent)) {error="race checkpoint requires its authored trigger box";return false;}
    unsigned opponents=0;next.attributes_.Value(*c,0x5839fa1au,0,&opponents);
    if(opponents>15) {error="race opponent count exceeds original roster";return false;}
    for(unsigned i=0;i<opponents;++i)next.opponents_.push_back(next.attributes_.Number(*c,0x5839fa1au,i));
    next.closed_=event.type==1||event.type==3;next.laps_=next.closed_?event.laps:1;
    if(!next.laps_||next.laps_>99) {error="invalid authored race lap count";return false;}
    *this=std::move(next);error.clear();return true;
}
bool NativeRaceRoute::Bounds(float* low,float* high) const {
    if(points_.empty()||!low||!high)return false;
    std::copy(points_[0].position.begin(),points_[0].position.end(),low);
    std::copy(points_[0].position.begin(),points_[0].position.end(),high);
    for(const auto& point:points_)for(unsigned i=0;i<3;++i) {
        low[i]=std::min(low[i],point.position[i]);high[i]=std::max(high[i],point.position[i]);
    }
    return true;
}
bool NativeRaceRoute::Load(const std::filesystem::path& root,const NativeQuickRaceEvent& event,
                           world::NativeRoadNetwork& roads,std::string& error) {
    NativeRaceRoute next;
    if(event.type<0||event.type>5) {error="race route requires an ordinary local race type";return false;}
    if(!next.LoadGeometry(root,event,error))return false;
    const auto* collection=next.attributes_.image.Find(Gameplay,event.collectionKey);
    if(!collection||!next.attributes_.Number(*collection,0xb0a24adcu)) {error="race has no authored finish marker";return false;}
    next.roads_=&roads;
    next.movement_=roads.Navigation();next.search_={roads.Search(),AlreadyWalked,Shortcut};
    // 788A10's barrier resolver exempts the roads at linked route markers.
    std::vector<unsigned short> exempt;
    unsigned linkedCount=0;next.attributes_.Value(*collection,0xf380286bu,0,&linkedCount);
    if(linkedCount>32) {error="race linked route count exceeds barrier resolver storage";return false;}
    for(unsigned i=0;i<linkedCount;++i) {
        NativeRacePose pose;
        if(!next.Pose(next.attributes_.Number(*collection,0xf380286bu,i),pose,error))return false;
        world::WRoadNav nav;next.InitializeNavigator(nav,false);nav.field_7c=1;
        if(world::WRoadNav::InitializeAtPoint(&nav,pose.position.data(),pose.forward.data(),1,1))
            exempt.push_back(Read<unsigned short>(roads.Segments().data()+nav.segmentIndex*22,6));
    }
    if(!ResolveRaceBarriers(roads,next.barriers_,exempt,error))return false;
    // ResolveShortcuts (788890) starts with a clean per-race shortcut map.
    auto roadTable=roads.Roads();
    for(std::size_t i=0;i<roadTable.size();i+=8)const_cast<unsigned char*>(roadTable.data())[i+4]=0xff;
    for(unsigned i=0;i<roads.SegmentCount();++i) {
        auto* p=const_cast<unsigned char*>(roads.Segments().data())+i*22;
        p[10]&=0x7f;
    }
    unsigned shortcutCount=0;next.attributes_.Value(*collection,0x7b6d296eu,0,&shortcutCount);
    if(shortcutCount>32) {error="race shortcut count exceeds native shortcut mask";return false;}
    for(unsigned i=0;i<shortcutCount;++i) {
        const auto key=next.attributes_.Number(*collection,0x7b6d296eu,i);
        if(!key)continue;
        NativeRacePose pose;if(!next.Pose(key,pose,error))return false;
        world::WRoadNav nav;next.InitializeNavigator(nav,false);nav.field_7c=1;
        if(world::WRoadNav::InitializeAtPoint(&nav,pose.position.data(),pose.forward.data(),1,1)) {
            const auto road=Read<unsigned short>(roads.Segments().data()+nav.segmentIndex*22,6);
            if(road>=roadTable.size()/8) {error="race shortcut marker has no road owner";return false;}
            const_cast<unsigned char*>(roadTable.data())[road*8+4]=static_cast<unsigned char>(i);
        }
    }
    for(unsigned i=0;i<roads.SegmentCount();++i) {
        auto* p=const_cast<unsigned char*>(roads.Segments().data())+i*22;
        const auto road=Read<unsigned short>(p,6);
        if(road<roadTable.size()/8&&roadTable[road*8+4]!=0xff)p[10]|=0x80;
    }
    const unsigned legs=unsigned(next.points_.size())-(next.closed_?0:1);
    const auto source=roads.Search();
    PackedRouteRoads lengths({source.records,source.roads,source.lengthScale,
        [](void*) {return 0.061036088f;},source.lengthScale,[](void*) {return 65536.f;}});
    std::vector<RouteVector> positions(next.points_.size()),headings(next.points_.size());
    for(unsigned i=0;i<next.points_.size();++i) {
        std::copy(next.points_[i].position.begin(),next.points_[i].position.end(),positions[i].value);
        std::copy(next.points_[i].forward.begin(),next.points_[i].forward.end(),headings[i].value);
    }
    for(unsigned i=0;i<legs;++i) {
        const unsigned to=i%(unsigned(next.points_.size())-1)+1;
        world::WRoadNav nav{};next.InitializeNavigator(nav,false);
        NativeRaceRouteLeg leg;
        RaceLegNavigation navigation(nav,lengths,leg);
        unsigned char invalid=0;
        const float measured=MeasureCheckpointRoute(navigation,lengths,positions.data(),headings.data(),i,to,invalid);
        if(!invalid&&(nav.navigationMode!=3||nav.searchResult.status!=1||nav.searchResult.path.empty())) {
            error="no complete road path between race markers";return false;
        }
        // DetermineRaceLength (5FEF30) keeps the measured chord when the
        // road search fails. The authored checkpoint still owns its trigger.
        if(invalid)leg.shortcuts.clear();
        else leg.segments=nav.searchResult.path;
        leg.sourceProgress=nav.segmentProgress;leg.targetProgress=nav.field_2dc;
        if(!ReadPathEnds(roads,leg.segments,nav.segmentEnd,leg.ends,error))return false;
        for(auto& path:leg.shortcuts){
            const auto initialEnd=path.ends.front();
            if(!ReadPathEnds(roads,path.segments,initialEnd,path.ends,error))return false;
        }
        leg.length=measured;
        if(!(leg.length>0)||!std::isfinite(leg.length)) {error="invalid race marker path distance";return false;}
        for(auto segment:leg.segments)
            if(next.segments_.empty()||next.segments_.back()!=segment)next.segments_.push_back(segment);
        next.legs_.push_back(std::move(leg));
    }
    world::WRoadNav finish;next.InitializeNavigator(finish,false);
    RoadNavigatorRoute finishNavigation(finish,lengths);
    MarkRouteRoads(finishNavigation,lengths,next.points_.back().position.data(),next.points_.back().forward.data());
    if(!next.SetLaps(next.laps_,error))return false;
    *this=std::move(next);error.clear();return true;
}
bool NativeRaceRoute::SetLaps(unsigned laps,std::string& error) {
    if(!laps||laps>99||(!closed_&&laps!=1)) {error="unsupported selected lap count";return false;}
    laps_=laps;
    if(!legs_.empty()) {
        float total=0;for(const auto& leg:legs_)total=RouteStoredSum(total,leg.length);
        length_=closed_ ? RouteRaceTotal(int(laps_)-1,RouteStoredDifference(total,legs_.front().length),
            RouteStoredDifference(total,legs_.back().length)) : total;
    }
    error.clear();return true;
}
bool NativeRaceRoute::BuildGrid(std::span<const unsigned> characters,std::vector<NativeRaceSpawn>& output,std::string& error) {
    if(!roads_||points_.empty()||characters.empty()||characters.size()>16) {error="invalid race grid roster";return false;}
    std::vector<NativeRaceSpawn> grid;grid.reserve(characters.size());
    world::WRoadNav nav;InitializeNavigator(nav,false);nav.navigationMode=2;nav.field_7c=1;
    float backwards[3];for(unsigned i=0;i<3;++i)backwards[i]=-points_[0].forward[i];
    if(!world::WRoadNav::InitializeAtPoint(&nav,points_[0].position.data(),backwards,0,1)) {error="cannot place race grid on authored road";return false;}
    float side=1.5f;
    for(unsigned character:characters) {
        NativeRaceSpawn spawn;spawn.characterKey=character;
        if(character==0) {
            // WarpPlayer611570 uses the authored start directly. The player
            // has no driver collection, so PlaceRacers61DBE0 skips its road
            // advance and side change before placing the first opponent.
            spawn.pose=points_[0];
            grid.push_back(spawn);
            continue;
        }
        const auto* c=attributes_.image.Find(Gameplay,character);
        const auto placement=c?attributes_.Number(*c,0xfb84be75u):0;
        if(placement) {if(!Pose(placement,spawn.pose,error))return false;}
        else {
            // RaceInitialization::Initialize (61DBE0): seven
            // metres backwards per vehicle and alternating 1.5 metre sides.
            nav.Advance(std::bit_cast<unsigned>(7.0f),backwards,0);
            if(!nav.field_50) {error="race grid road navigator became invalid";return false;}
            const float* direction=&nav.field_bc;
            for(unsigned i=0;i<3;++i)spawn.pose.forward[i]=-direction[i];
            const float across[3]={spawn.pose.forward[2],0,-spawn.pose.forward[0]};
            math::WithPrecision([&]<class Real>{for(unsigned i=0;i<3;++i){
                volatile float scaled=Real(across[i])*Real(side);
                volatile float moved=Real(nav.position[i])+Real(scaled);
                spawn.pose.position[i]=moved;
            }});
        }
        grid.push_back(spawn);side=-side;
    }
    output=std::move(grid);error.clear();return true;
}
bool NativeRaceProgress::Update(const NativeRaceRoute& route,const float* position,std::string& error) {
    return UpdateObserved(route,position,error,nullptr,0);
}
bool NativeRaceProgress::Update(const NativeRaceRoute& route,const car::NativeDrivingVehicle& vehicle,
                               float elapsed,std::string& error) {
    return UpdateObserved(route,vehicle.State().body.data()+12,error,&vehicle,elapsed);
}
bool NativeRaceProgress::UpdateObserved(const NativeRaceRoute& route,const float* position,std::string& error,
                                       const car::NativeDrivingVehicle* vehicle,float elapsed) {
    if(route.Points().size()<2||route.Legs().empty()||!position) {error="race progress has no loaded route";return false;}
    for(unsigned i=0;i<3;++i)if(!std::isfinite(position[i])) {error="non-finite racer position";return false;}
    if(finished)return true;
    const auto legIndex=CurrentLeg(route);
    if(legIndex>=route.Legs().size()||nextPoint>=route.Points().size()) {error="invalid ordered race progress state";return false;}
    const auto& point=route.Points()[nextPoint];
    world::WRoadNav nav;route.InitializeNavigator(nav,false);
    // Runtime road seating follows the car through junctions (WRoadNav's
    // initialized +54=0). The marker-measurement owner uses +54=1 instead;
    // FindClosestSegment785A00 then excludes every junction and can pin
    // several physical cars to the same neighbouring segment endpoint.
    nav.field_54=0;
    const bool onRoad=world::WRoadNav::InitializeAtPoint(&nav,position,point.forward.data(),1,0)!=0;
    const auto& leg=route.Legs()[legIndex];
    auto found=onRoad?std::find(leg.segments.begin(),leg.segments.end(),unsigned(nav.segmentIndex)):leg.segments.end();
    std::optional<float> section;
    if(found!=leg.segments.end()) {
        float walked=0;
        for(auto i=leg.segments.begin();i!=found;++i)
            walked=RouteStoredSum(walked,float(world::RoadSegmentLength(nav.movementBindings->sampling.road,*i)));
        const auto offset=std::size_t(found-leg.segments.begin());
        const float progress=nav.segmentEnd==leg.ends[offset]?nav.segmentProgress:1-nav.segmentProgress;
        walked=RouteStoredSum(walked,float(world::RoadSegmentLength(nav.movementBindings->sampling.road,nav.segmentIndex))*progress);
        walked=RouteStoredDifference(walked,float(world::RoadSegmentLength(nav.movementBindings->sampling.road,leg.segments.front()))*leg.sourceProgress);
        section=std::clamp(walked,0.0f,leg.length);
    } else if(onRoad) section=ShortcutSection(nav,leg,position);
    if(section){
        float completed=0;
        if(lap) {
            for(unsigned i=0;i+1<route.Legs().size();++i)completed+=route.Legs()[i].length;
            if(lap>1)for(unsigned i=1;i<route.Legs().size();++i)completed+=(lap-1)*route.Legs()[i].length;
        }
        if(lap&&nextPoint>1)completed+=route.Legs().back().length;
        if(!(lap&&nextPoint==1))for(unsigned i=lap?1:0;i<legIndex;++i)completed+=route.Legs()[i].length;
        distance=std::clamp(completed+*section,0.f,route.Length());
    }
    bool intersects=false;
    if(placed && vehicle) {
        // CheckRigidBody7669F0 fires on swept box contact. In particular the
        // front of the car can reach a marker before its centre crosses it.
        intersects=NativeVehicleTouchesRaceTrigger(*vehicle,point,elapsed);
    } else if(placed) {
        const auto signedDistance=[&](const float* p) {
            float sum=0;
            for(unsigned i=0;i<3;++i)sum+=(p[i]-point.position[i])*point.forward[i];
            return sum;
        };
        const float from=signedDistance(previous.data()),to=signedDistance(position);
        if(from<0 && to>=0) {
            intersects=math::WithPrecision([&]<class Real>() {
                const float t=math::StoreCalculation32(-Real(from)/(Real(to)-Real(from)));
                float crossing[3];for(unsigned i=0;i<3;++i)
                    crossing[i]=math::StoreCalculation32((Real(position[i])-Real(previous[i]))*Real(t)+Real(previous[i]));
                const Real side=(Real(crossing[0])-Real(point.position[0]))*Real(point.forward[2])-
                                (Real(crossing[2])-Real(point.position[2]))*Real(point.forward[0]);
                const Real height=Real(crossing[1])-Real(point.position[1]);
                return std::abs(side)<Real(point.triggerHalfExtents[0])&&
                       height>=-Real(point.triggerHalfExtents[1])&&height<Real(point.triggerHalfExtents[1]);
            });
        }
    }
    if(intersects) {
        if(nextPoint+1==route.Points().size()) {
            ++lap;if(!route.Closed()||lap>=route.Laps()) {finished=true;distance=route.Length();}
            nextPoint=1;
        } else ++nextPoint;
    }
    for(unsigned i=0;i<3;++i)previous[i]=position[i];
    placed=true;
    fraction=route.Length()>0?std::clamp(distance/route.Length(),0.0f,1.0f):0;
    error.clear();return true;
}
}
