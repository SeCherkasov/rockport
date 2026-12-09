#include "game/ai/navigation/native_player_road_navigation.h"
#include "game/ai/navigation/road_walker.h"
#include "game/containers/record_range32.h"
#include "game/world/roads/road_navigator_placement.h"
#include "game/world/spatial/grid_traversal.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/geometry/geometry_kernels.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <limits>
#include <vector>

namespace nfs::math {Calculation UMath_Normalize(float*);}
namespace nfs::ai {
namespace {
template<class T>T Read(const void* p,unsigned offset){T v;std::memcpy(&v,static_cast<const unsigned char*>(p)+offset,sizeof v);return v;}
template<class Real>float Store(Real v){volatile float f=v;return f;}
void Init(world::WRoadNav& nav,const world::RoadNavigationBindings& bindings){
    nav={};nav.movementBindings=&bindings;nav.field_7c=1;nav.field_88=1;nav.field_2da=0xffff;
}
void CopySeat(world::WRoadNav& nav,const world::WRoadNav& source){
    nav.segmentIndex=source.segmentIndex;nav.segmentEnd=source.segmentEnd;nav.segmentProgress=source.segmentProgress;
    nav.field_2c1=source.field_2c1;nav.field_2c3=source.field_2c1;
    nav.laneOffset=nav.laneTarget=nav.laneStart=source.laneOffset;nav.field_50=source.field_50;
    const auto& records=nav.movementBindings->sampling.road.records;
    auto* segment=const_cast<unsigned char*>(records.segments(records.context))+std::ptrdiff_t(nav.segmentIndex)*22;
    const unsigned lane=std::bit_cast<unsigned>(nav.laneOffset);
    nav.SetBoundPos(segment,lane,0);nav.SetBoundPos(segment,lane,1);nav.SetControlPos(segment,1);nav.SetControlPos(segment,0);
    nav.RebuildSplines(segment);nav.EvaluateSplines(segment);nav.ClearCookieTrail();nav.UpdateCookieTrail(0x40400000u);
}
const unsigned char* Segment(const world::RoadNavigationBindings& b,int index){return b.sampling.road.records.segments(b.sampling.road.records.context)+std::ptrdiff_t(index)*22;}
const unsigned char* Node(const world::RoadNavigationBindings& b,unsigned index){return b.sampling.road.records.nodes(b.sampling.road.records.context)+index*32;}
const unsigned char* Onward(const world::RoadNavigationBindings& b,const unsigned char* node,unsigned excluding){
    for(unsigned i=0;i<node[16];++i){const auto* s=Segment(b,Read<unsigned short>(node,18+i*2));if(Read<unsigned short>(s,8)!=excluding&&!(s[10]&1))return s;}
    return nullptr;
}
template<class Real>Real Dot(const float* a,const float* b){return (Real(a[2])*b[2]+Real(a[1])*b[1])+Real(a[0])*b[0];}
template<class Real>Real Length(const float* v){return Real(math::SquareRootRaw(Store((Real(v[2])*v[2]+Real(v[1])*v[1])+Real(v[0])*v[0])));}
template<class Real>void Seat(world::WRoadNav& nav,const Step& spot,const float* extra,bool retainLane){
    const auto& b=*nav.movementBindings;const auto* s=Segment(b,static_cast<short>(spot.node));
    float direction[3];world::RoadSegmentDirection(b.sampling.road.records,s,direction);
    float along=spot.along;
    if(!spot.side){along=Store(Real(1)-along);for(float& f:direction)f=-f;}
    float control[3];
    if(retainLane){world::RoadControlVector(b.sampling,s,true,control);extra=control;nav.field_7c=0;}
    world::WRoadNav::SetPathPolicy(&nav,0);nav.laneType=3;nav.navigationMode=2;
    nav.SeatOnLink(static_cast<short>(spot.node),std::bit_cast<unsigned>(along),extra,direction,retainLane);
    const float lane=retainLane?std::bit_cast<float>(unsigned(spot.unk_0c)):Store(nav.Snap(std::bit_cast<unsigned>(nav.laneOffset)));
    nav.ChangeLanes(std::bit_cast<unsigned>(lane),0);
}

// 441C80/422D50/415F60: the original candidate ordering, bounded walk and
// three published path spots, using native road/grid providers.
template<class Real>struct Walker {
    const world::RoadNavigationBindings& b;
    RoadWalker state{};
    void Evaluate(const Step& end,bool lifted){
        auto& w=state;++w.endCount;
        Real running=w.candidateScore;float carried=Store(running);
        if(lifted){running+=Real(5);carried=Store(running);}
        if(!(running<w.bestScore))return;
        world::WRoadNav near;Init(near,b);Seat<Real>(near,end,w.spanTarget,false);
        float heading[3]{Store(Real(near.position[0])-w.candidatePosition[0]),0,Store(Real(near.position[2])-w.candidatePosition[2])};
        math::UMath_Normalize(heading);
        running=(Real(1)-Dot<Real>(heading,w.heading))*Real(16)+carried;carried=Store(running);
        if(!(running<w.bestScore))return;
        const Real step=w.reachRatio;
        const Real firstX=(Real(near.position[0])-w.candidatePosition[0])*step+w.candidatePosition[0];
        const float firstY=Store((Real(near.position[1])-w.candidatePosition[1])*step+w.candidatePosition[1]);
        const float firstZ=Store((Real(near.position[2])-w.candidatePosition[2])*step+w.candidatePosition[2]);
        const float target[3]{Store((firstX-w.reachTarget[0])*step+w.reachTarget[0]),Store((Real(firstY)-w.reachTarget[1])*step+w.reachTarget[1]),Store((Real(firstZ)-w.reachTarget[2])*step+w.reachTarget[2])};
        world::WRoadNav far;Init(far,b);Seat<Real>(far,w.reachStep,target,false);
        heading[0]=Store(Real(far.position[0])-w.candidatePosition[0]);heading[1]=0;heading[2]=Store(Real(far.position[2])-w.candidatePosition[2]);
        math::UMath_Normalize(heading);
        const float farCost=Store((Real(1)-Dot<Real>(heading,w.heading))*Real(24));
        float facing[3]{near.segmentDirection[0],0,near.segmentDirection[2]};math::UMath_Normalize(facing);
        Real total=Real(1)-Dot<Real>(facing,w.heading);total=total+total;total+=Real(farCost)+carried;
        if(far.segmentIndex!=w.knownNodes[0]&&far.segmentIndex!=w.knownNodes[1])total+=Real(2);
        if(!(total<w.bestScore))return;
        w.bestScore=Store(total);
        std::memcpy(&w.unk_08,&w.candidateStep,16);
        w.unk_18=static_cast<unsigned short>(far.segmentIndex);w.unk_1c=static_cast<signed char>(far.segmentEnd);w.unk_20=std::bit_cast<unsigned>(far.segmentProgress);w.unk_24=std::bit_cast<unsigned>(far.laneOffset);
        w.unk_28=static_cast<unsigned short>(near.segmentIndex);w.unk_2c=static_cast<signed char>(near.segmentEnd);w.unk_30=std::bit_cast<unsigned>(near.segmentProgress);w.unk_34=std::bit_cast<unsigned>(near.laneOffset);
    }
    void Walk(const Step& start,float reach,float span,unsigned mode){
        auto& w=state;++w.walkCount;Real carried=start.along;int side=start.side;unsigned number=start.node;
        const auto* record=Segment(b,static_cast<short>(number));
        for(;;){
            const unsigned flags=Read<unsigned short>(record,10);if((flags&0x40)&&side==0)return;
            const Real unit=Real(Read<unsigned short>(record,4))*b.sampling.road.lengthScale(b.sampling.road.records.context);
            mode=((mode&255)||((flags>>1)&1)!=((flags>>5)&1))?1:0;
            if(reach>0){const Real place=Real(reach)/unit+carried;if(place<=Real(1))w.reachStep={static_cast<unsigned short>(number),0,side,Store(place),0};}
            const Real stretch=Real(span)/unit;const float spilled=Store(stretch);
            if(stretch+carried<=Real(1)){const Step end{static_cast<unsigned short>(number),0,side,Store(Real(spilled)+carried),0};Evaluate(end,mode!=0);return;}
            const Real left=unit*(Real(1)-carried);const auto* node=Node(b,Read<unsigned short>(record,unsigned(side)*2));
            reach=Store(Real(reach)-left);span=Store(Real(span)-left);
            if(const auto* ahead=Onward(b,node,static_cast<unsigned short>(number))){side=Node(b,Read<unsigned short>(ahead,0))==node?1:0;number=Read<unsigned short>(ahead,8);record=ahead;carried=0;continue;}
            if(w.endCount>=10)return;
            for(unsigned taken=0;taken<node[16]&&w.endCount<10;++taken){
                if(w.walkCount>=32)return;const auto other=Read<unsigned short>(node,18+taken*2);if(other==static_cast<unsigned short>(number))continue;
                const auto* peer=Segment(b,other);const unsigned f=Read<unsigned short>(peer,10);
                if((((f>>13)|(f>>12))&1)|| (w.requireNodeFlag15&&!(f&0x8000)))continue;
                const Step mark{other,0,Node(b,Read<unsigned short>(peer,0))==node?1:0,0,0};Walk(mark,reach,span,mode);
            }
            return;
        }
    }
    bool Find(const float* position,const float* direction,float reach,float span,unsigned node,int side){
        auto& w=state;std::copy_n(direction,3,w.heading);w.reachRatio=Store(Real(reach)/span);w.knownNodes[0]=static_cast<unsigned short>(node);w.knownNodes[1]=0xffff;
        if(static_cast<short>(node)>=0){const auto* n=Node(b,Read<unsigned short>(Segment(b,static_cast<short>(node)),unsigned(side)*2));if(const auto* ahead=Onward(b,n,static_cast<unsigned short>(node)))w.knownNodes[1]=Read<unsigned short>(ahead,8);}
        math::UMath_Normalize(w.heading);
        for(unsigned i=0;i<3;++i){w.reachTarget[i]=Store(Real(reach)*w.heading[i]+position[i]);w.spanTarget[i]=Store(Real(span)*w.heading[i]+position[i]);}
        const auto& records=b.sampling.road.records;void* context=records.context;const void* grid=b.nearby.grid(context);
        world::GridCellList cells;world::CollectGridAroundPoint(grid,position,25,cells);std::vector<short> keys;
        for(int cell:cells){const auto* bucket=b.nearby.cell(context,grid,unsigned(cell));if(!bucket)continue;const unsigned count=bucket[11],offset=Read<unsigned short>(bucket,18);for(unsigned i=0;i<count;++i)keys.push_back(Read<short>(bucket,20+offset+i*4));}
        std::sort(keys.begin(),keys.end());keys.erase(std::unique(keys.begin(),keys.end()),keys.end());
        std::vector<containers::RawRecord32> candidates;
        world::WRoadNav nav;Init(nav,b);world::WRoadNav::SetPathPolicy(&nav,0);nav.laneType=3;nav.navigationMode=2;
        for(short key:keys){
            if(int(key)>=b.nearby.segmentCount(context))continue;
            nav.PlaceOnSegment(key,position,w.heading,0);const auto* s=Segment(b,nav.segmentIndex);
            if((s[10]&0x40)&&nav.segmentEnd==0)nav.Reverse();
            const float lane=Store(nav.Snap(std::bit_cast<unsigned>(nav.laneOffset)));if(lane!=nav.laneOffset)nav.ChangeLanes(std::bit_cast<unsigned>(lane),0);
            const Real dz=Real(position[2])-nav.position[2],dx=Real(position[0])-nav.position[0];
            const Real across=std::max(Real(math::SquareRootRaw(Store(dx*dx+dz*dz)))-Real(2),Real(0));
            const Real high=std::max(std::abs(Real(position[1])-nav.position[1])-Real(2),Real(0));const float score=Store(high*Real(3)+across);
            float hx=nav.segmentDirection[0],hy=0;const float hz=nav.segmentDirection[2];const Real length=Real(math::SquareRootRaw(Store(Real(hx)*hx+Real(hz)*hz)));Real depth=hz;
            if(length!=Real(0)){const Real inverse=Real(1)/length;hx=Store(Real(hx)*inverse);hy=Store(Real(0)*inverse);depth=inverse*hz;}
            const Real dot=(Real(hy)*w.heading[1]+depth*w.heading[2])+Real(hx)*w.heading[0];const Real turn=Real(1)-dot;
            containers::RawRecord32 c{};c.words[0]=std::bit_cast<unsigned>(Store(turn+turn+score));c.words[1]=static_cast<unsigned short>(nav.segmentIndex);c.words[2]=unsigned(static_cast<int>(static_cast<signed char>(nav.segmentEnd)));c.words[3]=std::bit_cast<unsigned>(nav.segmentProgress);c.words[4]=std::bit_cast<unsigned>(nav.laneOffset);for(unsigned i=0;i<3;++i)c.words[5+i]=std::bit_cast<unsigned>(nav.position[i]);candidates.push_back(c);
        }
        if(candidates.empty())return false;
        containers::RecordRange32::Sort(candidates.data(),candidates.data()+candidates.size(),int(candidates.size()));w.bestScore=std::numeric_limits<float>::max();
        for(const auto& c:candidates){if(w.walkCount>=32)break;w.candidateScore=std::bit_cast<float>(c.words[0]);if(w.candidateScore>=w.bestScore)break;w.candidateStep={static_cast<unsigned short>(c.words[1]),0,static_cast<int>(c.words[2]),std::bit_cast<float>(c.words[3]),static_cast<int>(c.words[4])};for(unsigned i=0;i<3;++i)w.candidatePosition[i]=std::bit_cast<float>(c.words[5+i]);Walk(w.candidateStep,reach,span,0);if(w.endCount>=10)break;}
        return w.bestScore<std::numeric_limits<float>::max();
    }
};
}

void NativePlayerRoadNavigation::Bind(const world::RoadNavigationBindings& bindings){
    *this={};bindings_=&bindings;Init(near_,bindings);Init(next_,bindings);
}
bool NativePlayerRoadNavigation::IsOnLegalRoad() const {
    if(!near_.field_50)return false;
    const auto* road=Segment(*bindings_,near_.segmentIndex);
    if(road[10]&1)road=Onward(*bindings_,Node(*bindings_,Read<unsigned short>(road,unsigned(static_cast<signed char>(near_.segmentEnd))*2)),static_cast<unsigned short>(near_.segmentIndex));
    return road&&!(road[10]&2);
}
void NativePlayerRoadNavigation::AdvanceTime(float dt){time_=Store(math::Calculation(time_)+dt);}
void NativePlayerRoadNavigation::FindRoad(const float* position,const float* velocity,float speed){
    searchTime_=time_;
    math::WithPrecision([&]<class Real>(){
        const Real inverse=Real(1)/speed;float direction[3];for(unsigned i=0;i<3;++i)direction[i]=Store(Real(velocity[i])*inverse);
        const float reach=Store(std::max(inverse+inverse,Real(1))*speed),span=Store(std::max(inverse*Real(90),Real(2))*speed);
        Walker<Real> walker{*bindings_};if(!walker.Find(position,direction,reach,span,knownSegment_,knownSide_))return;
        const auto& w=walker.state;Step first{},second{},third{};std::memcpy(&first,&w.unk_08,16);std::memcpy(&second,&w.unk_18,16);std::memcpy(&third,&w.unk_28,16);
        Seat<Real>(near_,first,nullptr,true);Seat<Real>(next_,second,nullptr,true);knownSegment_=static_cast<unsigned short>(next_.segmentIndex);knownSide_=static_cast<signed char>(next_.segmentEnd);
        world::WRoadNav far;Init(far,*bindings_);Seat<Real>(far,third,nullptr,true);std::copy_n(far.position,3,far_.begin());math::NormaliseIntoGated(far.segmentDirection,farHeading_.data());
    });
}
void NativePlayerRoadNavigation::FollowExisting(const float* offset,const float* velocity,float speed){
    refreshTime_=time_;
    math::WithPrecision([&]<class Real>(){
        float ahead[3];math::NormaliseIntoGated(near_.segmentDirection,ahead);float side[3]{ahead[2],0,-ahead[0]};math::UMath_Normalize(side);
        Real along=Real(ahead[1])*offset[1];along+=Real(offset[2])*ahead[2];along+=Real(offset[0])*ahead[0];const float alongWord=Store(along);
        if(along>Real(.05f)){Real across=Real(side[2])*offset[2];across+=Real(side[1])*offset[1];across+=Real(side[0])*offset[0];const float lane=Store(near_.Snap(std::bit_cast<unsigned>(Store(across+near_.laneOffset))));near_.ChangeLanes(std::bit_cast<unsigned>(lane),0);near_.Advance(std::bit_cast<unsigned>(alongWord),near_.segmentDirection,0);}
        const float length=Store(math::LengthOf_410180(velocity));
        const Real gap=Real(length)-Real(math::geometry::Distance3DRaw(next_.position,near_.position,true));const float excess=Store(gap);if(!(gap>Real(.05f)))return;
        float aim[3];for(unsigned i=0;i<3;++i)aim[i]=Store(Real(far_[i])-next_.position[i]);math::UMath_Normalize(aim);
        float front[3];math::NormaliseIntoGated(next_.segmentDirection,front);const float flank[3]{front[2],0,-front[0]};
        Real slip=Real(flank[2])*velocity[2];slip+=Real(flank[1])*velocity[1];slip+=Real(flank[0])*velocity[0];slip/=speed;slip*=excess;
        const float lane=Store(next_.Snap(std::bit_cast<unsigned>(Store(Real(next_.laneOffset)+slip))));
        Real push=Real(aim[1])*front[1];push+=Real(aim[2])*front[2];push+=Real(aim[0])*front[0];push*=excess;
        next_.ChangeLanes(std::bit_cast<unsigned>(lane),0);next_.Advance(std::bit_cast<unsigned>(Store(push)),aim,0);
    });
}
void NativePlayerRoadNavigation::Update(const float* position,const float* heading,const float* velocity){
    math::WithPrecision([&]<class Real>(){
        float offset[3];for(unsigned i=0;i<3;++i)offset[i]=Store(Real(position[i])-near_.position[i]);
        const Real wideZ=Real(position[2])-near_.position[2];
        const Real anchorDistance=Real(math::SquareRootRaw(Store((wideZ*offset[2]+Real(offset[1])*offset[1])+Real(offset[0])*offset[0])));
        const bool close=anchorDistance<Real(20)&&near_.field_50&&next_.field_50;
        if(!(close&&Real(time_)-refreshTime_<Real(.02f))){
            float motion[3];std::copy_n(velocity,3,motion);float speed=Store(Length<Real>(motion));
            if(close&&Real(time_)-searchTime_<Real(.33f))FollowExisting(offset,motion,speed);
            else{if(speed<1){std::copy_n(heading,3,motion);speed=Store(math::LengthOf_410180(motion));}FindRoad(position,motion,speed);}
        }
    });
}
void NativePlayerRoadNavigation::UpdateLookAhead(const float* position,const float* heading,const float* velocity){
    Update(position,heading,velocity);
    math::WithPrecision([&]<class Real>(){
        if(!(Real(time_)-lookAheadTime_>Real(.33f))||!near_.field_50)return;
        world::WRoadNav nav;Init(nav,*bindings_);CopySeat(nav,near_);
        nav.field_51=0;nav.laneType=3;const unsigned flags=Read<unsigned short>(Segment(*bindings_,near_.segmentIndex),10);nav.field_53=static_cast<unsigned char>((~(flags>>5)^(flags>>1))&1u);world::WRoadNav::SetPathPolicy(&nav,0);nav.navigationMode=2;
        lookAheadTime_=time_;const Real reach=Length<Real>(velocity)*Real(7.8f)+Real(8);const float distance=Store(reach>Real(500)?Real(500):reach);const float zero[3]{};
        nav.Advance(std::bit_cast<unsigned>(distance),zero,0);std::copy_n(nav.position,3,lookAhead_.begin());
    });
}
}
