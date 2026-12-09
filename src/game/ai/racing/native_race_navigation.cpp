#include "game/ai/racing/native_race_navigation.h"
#include "game/ai/racing/native_race_avoidables.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/scalar/interval.h"
#include "game/math/scalar/inverse_trigonometry.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/native_transcendentals.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <limits>

namespace nfs::math { Calculation UMath_Normalize(float*); }

namespace nfs::ai {
namespace {
unsigned Bits(float value) { return std::bit_cast<unsigned>(value); }
float Float(unsigned value) { return std::bit_cast<float>(value); }
template<class Real> float Store(Real value) { volatile float result=value;return result; }
world::NavCookie& Cookie(world::CookieTrail& ring,int index) {
    const int slot=ring.count<ring.capacity?index%ring.count:(ring.lastIndex+index+1)%ring.capacity;
    return *(reinterpret_cast<world::NavCookie*>(&ring+1)+slot);
}
template<class Real> Real Normalize(float* vector) {
    return Real(math::UMath_Normalize(vector));
}
template<class Real> int Closest(world::CookieTrail& ring,const float* point) {
    int found=-1;float best=-1,previous=0;
    for(int i=0;i<ring.count;++i) {
        const auto& record=Cookie(ring,i);
        const float x=Store(Real(point[0])-Real(Float(record.words[12])));
        const float z=Store(Real(point[2])-Real(Float(record.words[14])));
        const Real along=Real(z)*Real(Float(record.words[5]))+Real(x)*Real(Float(record.words[4]));
        const Real distance=Real(x)*Real(x)+Real(z)*Real(z);
        if((i==0&&along<Real(0)) || (i>0&&along*Real(previous)<Real(0)&&
                                      (found<0||distance<Real(best)))) {
            found=i;best=Store(distance);
        }
        previous=Store(along);
    }
    return found;
}
}

// IsSegmentInCookieTrail7700B0, using the attached native pointer layout.
bool NativeRaceTrailContains(const world::WRoadNav& nav,unsigned segment,bool includePassed) {
    if(!nav.cookieTrail)return false;
    auto& ring=*nav.cookieTrail;
    for(int i=includePassed?0:nav.field_4;i<ring.count;++i)
        if((Cookie(ring,i).segmentAndDirection&0x7fffu)==segment)return true;
    return false;
}

// UpdateCookieTrail, 0x76EC70. No foreign-address allocation is involved.
void UpdateNativeRaceTrail(world::WRoadNav& nav,unsigned thresholdWord) {
    if(!nav.field_50||!nav.trailEnabled||!nav.cookieTrail)return;
    auto& ring=*nav.cookieTrail;
    if(ring.capacity<=0)return;
    math::WithPrecision([&]<class Real>() {
        float reach=0;
        const int occupied=ring.count;
        if(occupied) {
            const auto& last=Cookie(ring,occupied-1);
            float delta[3];
            for(unsigned i=0;i<3;++i)delta[i]=Store(Real(nav.position[i])-Real(Float(last.words[12+i])));
            const Real span=Real(math::LengthOf_410180(delta));
            if(!(span>=Real(Float(thresholdWord))))return;
            const Real along=Real(delta[0])*Real(Float(last.words[4]))+
                             Real(delta[2])*Real(Float(last.words[5]));
            // UpdateCookieTrail76EC70 tolerates a small backward projection
            // (rdata895C44), preserving history across adjacent road tangents.
            if(along<Real(-.99f))nav.ClearCookieTrail();
            reach=Store(span);
        }
        // Padding has no consumer. Keep its prior words when publishing the next
        // record, just as the native 16-word stack copy does.
        world::NavCookie record=nav.currentCookie;
        record.words[6]=Bits(reach);record.words[7]=nav.field_94;record.words[10]=0;
        for(unsigned i=0;i<3;++i)record.words[12+i]=Bits(nav.position[i]);
        record.segmentAndDirection=static_cast<unsigned short>((unsigned(nav.segmentEnd&1)<<15)|
                                           (static_cast<unsigned short>(nav.segmentIndex)&0x7fff));
        // NavCookie::SetSegmentParameter, 0x764C20, saturating normalized ushort.
        const Real parameter=nav.segmentProgress>0?
            Real(std::min(nav.segmentProgress,1.f)):Real(0);
        record.segmentParameter=static_cast<unsigned short>(
            math::IntegerConversion::ToInt32(parameter*Real(65535)));
        record.words[0]=Bits(nav.firstLaneEdge[0]);record.words[1]=Bits(nav.firstLaneEdge[2]);
        record.words[2]=Bits(nav.secondLaneEdge[0]);record.words[3]=Bits(nav.secondLaneEdge[2]);
        const float firstX=Store(Real(nav.firstLaneEdge[0])-Real(nav.position[0]));
        const float firstZ=Store(Real(nav.firstLaneEdge[2])-Real(nav.position[2]));
        const float secondX=Store(Real(nav.secondLaneEdge[0])-Real(nav.position[0]));
        const float secondZ=Store(Real(nav.secondLaneEdge[2])-Real(nav.position[2]));
        const float normal[]{-Store(Real(secondZ)-Real(firstZ)),Store(Real(secondX)-Real(firstX))};
        float unit[2];math::NormalisePlanar(unit,normal);
        record.words[4]=Bits(unit[0]);record.words[5]=Bits(unit[1]);
        record.words[8]=Bits(Store(Real(unit[1])*Real(firstX)-Real(firstZ)*Real(unit[0])));
        record.words[9]=Bits(Store(Real(unit[1])*Real(secondX)-Real(secondZ)*Real(unit[0])));
        if(occupied==0)nav.currentCookie=record;
        if(ring.count==ring.capacity)nav.field_4=std::max(nav.field_4-1,0);
        ring.lastIndex=(ring.lastIndex+1)%ring.capacity;
        if(ring.count<ring.capacity)++ring.count;
        *(reinterpret_cast<world::NavCookie*>(&ring+1)+ring.lastIndex)=record;
    });
}

// CookieTrailCurvature, 0x778910: weighted signed bends and occlusion bend.
float NativeRaceTrailCurvature(world::WRoadNav& nav,const float* point,const float* heading) {
    if(!nav.cookieTrail)return 0;
    return math::WithPrecision([&]<class Real>() {
        auto& ring=*nav.cookieTrail;float turn=0,bend=0;
        constexpr float pi=std::bit_cast<float>(0x40490fdbu);
        if(ring.count>2&&nav.trailEnabled&&(nav.occlusionSide[0]||nav.occlusionSide[1])) {
            float toward[3]{Store(Real(nav.occludedPosition[0])-Real(point[0])),0,
                            Store(Real(nav.occludedPosition[2])-Real(point[2]))};
            float reach=Store(Normalize<Real>(toward));
            const int index=Closest<Real>(ring,nav.occlusionApex);
            if(reach>1&&index>=0) {
                const auto& record=Cookie(ring,index);
                reach=std::max(reach,Store(std::fabs(Real(Float(record.words[9]))-
                                                      Real(Float(record.words[8])))));
                float along[3]{Store(Real(nav.position[0])-Real(nav.occlusionApex[0])),0,
                               Store(Real(nav.position[2])-Real(nav.occlusionApex[2]))};
                Normalize<Real>(along);
                const float sine=Store(std::clamp(Real(toward[2])*Real(along[0])-
                                                  Real(along[2])*Real(toward[0]),Real(-1),Real(1)));
                turn=Store(std::fabs(Real(math::ArcSine(sine))));
                if(Real(along[2])*Real(toward[2])+Real(toward[0])*Real(along[0])<Real(0))
                    turn=Store(Real(pi)-Real(turn));
                reach=std::max(reach,1.f);
                turn=Store(Real(nfs::Sine(std::min(turn,std::bit_cast<float>(0x3fc90fdbu))))*Real(turn));
                if(nav.occlusionSide[1]) {
                    const float lean=Store((Real(toward[2])*Real(heading[2])+Real(toward[1])*Real(heading[1]))+
                                            Real(toward[0])*Real(heading[0]));
                    const Real ramp=math::InverseLerp_401ae0(Store(Real(lean)-Real(Float(nav.unk_64))),0,lean);
                    turn=Store(ramp*ramp*Real(turn));
                }
                turn=Store(Real(std::clamp(turn,0.f,pi))/Real(reach));
            }
        }
        Real weighted=0,total=0;float previous=0;
        for(int i=nav.field_4;i<ring.count;++i) {
            const auto& record=Cookie(ring,i);
            const float width=Float(record.words[7]);
            const float held=width<.01f?std::max(-.01f,width):.01f;
            if(i>nav.field_4) {
                const Real weight=Float(record.words[6]);
                weighted+=(Real(held)+Real(previous))*Real(.5f)*weight;total+=weight;
            }
            previous=held;
        }
        if(total>Real(0))bend=Store(std::fabs(weighted/total));
        return bend>turn?bend:turn;
    });
}

void UpdateNativeRaceRoadVisibility(world::WRoadNav& nav,const float* point,
                                   const race_avoidance::Input* avoidables) {
    if(!nav.trailEnabled)return;
    // UpdateOccluded776600 clears the previous obstruction before checking
    // whether the trail has any cookies. A fresh/reseated path must not keep
    // selecting its preceding occludedPosition through GetOccludedPosition4106D0.
    nav.occlusion[0]=nullptr;nav.occlusion[1]=nullptr;nav.field_60=0;nav.unk_64=0;
    if(!nav.cookieTrail||nav.cookieTrail->count<=0)return;
    math::WithPrecision([&]<class Real>() {
        auto& ring=*nav.cookieTrail;
        std::copy_n(nav.position,3,nav.occludedPosition);
        const int count=ring.count;
        Real lookAhead=2;float currentDot=0;
        int n=nav.field_4;
        for(;n<count;++n) {
            const auto& record=Cookie(ring,n);
            const float dx=Store(Real(point[0])-Real(Float(record.words[12])));
            const Real dz=Real(point[2])-Real(Float(record.words[14]));
            const Real dot=dz*Real(Float(record.words[5]))+Real(dx)*Real(Float(record.words[4]));
            const float roundedDot=Store(dot);
            if(dot>=Real(0)) {
                nav.field_4=n;currentDot=roundedDot;
                const Real offset=Real(dx)*Real(Float(record.words[5]))-dz*Real(Float(record.words[4]));
                const float left=Store(Real(Float(record.words[8]))-offset);
                const Real right=offset-Real(Float(record.words[9]));
                const float outBounds=nav.navigationMode==1?1.5f:1.f;
                const Real outside=(right>Real(left)?right:Real(left))+Real(outBounds);
                const Real excess=outside>Real(0)?outside:Real(0);
                const float maximum=nav.navigationMode==1?4.f:8.f;
                lookAhead=std::min(Real(maximum),(excess+excess)+lookAhead);
            }
            if(-lookAhead>Real(roundedDot))break;
        }
        auto& current=Cookie(ring,nav.field_4);
        if(nav.field_4+1<count) {
            const auto& next=Cookie(ring,nav.field_4+1);
            const float dx=Store(Real(point[0])-Real(Float(next.words[12])));
            const Real dz=Real(point[2])-Real(Float(next.words[14]));
            const Real sum=std::fabs(dz*Real(Float(current.words[5]))+
                                      Real(dx)*Real(Float(current.words[4])))+Real(currentDot);
            const float blend=sum>Real(.001f)?Store(Real(1)-Real(currentDot)/sum):1.f;
            const Real nextWeight=Real(1)-Real(blend);const float roundedWeight=Store(nextWeight);
            for(unsigned i=0;i<6;++i)nav.currentCookie.words[i]=Bits(Store(
                Real(blend)*Real(Float(current.words[i]))+nextWeight*Real(Float(next.words[i]))));
            float axis[]{Float(nav.currentCookie.words[4]),Float(nav.currentCookie.words[5])};
            math::NormalisePlanar(axis,axis);
            nav.currentCookie.words[4]=Bits(axis[0]);nav.currentCookie.words[5]=Bits(axis[1]);
            for(unsigned i=12;i<15;++i)nav.currentCookie.words[i]=Bits(Store(
                Real(blend)*Real(Float(current.words[i]))+Real(roundedWeight)*Real(Float(next.words[i]))));
            for(unsigned i=8;i<10;++i)nav.currentCookie.words[i]=Bits(Store(
                (Real(Float(next.words[i]))-Real(Float(current.words[i])))*Real(blend)+Real(Float(current.words[i]))));
        } else {
            nav.currentCookie=current;
            for(unsigned i=0;i<4;++i)nav.currentCookie.words[i]=Bits(Store(
                Real(currentDot)*Real(Float(current.words[4+(i&1)]))+Real(Float(current.words[i]))));
            nav.currentCookie.words[12]=Bits(Store(Real(currentDot)*Real(Float(current.words[4]))+
                                                     Real(Float(current.words[12]))));
            nav.currentCookie.words[14]=Bits(Store(Real(currentDot)*Real(Float(current.words[5]))+
                                                     Real(Float(current.words[14]))));
        }
        const auto& placed=nav.currentCookie;
        const float centreX=Store(Real(point[0])-Real(Float(placed.words[12])));
        const Real centreZ=Real(point[2])-Real(Float(placed.words[14]));
        const float offset=Store(Real(centreX)*Real(Float(placed.words[5]))-centreZ*Real(Float(placed.words[4])));
        const Real left=Real(Float(placed.words[8]))-Real(offset);
        const Real right=Real(offset)-Real(Float(placed.words[9]));
        nav.field_4c=Store((right>left?Real(Store(right)):left)+Real(nav.field_88));
        if(n>=count)return;
        // 77700B: HolePunch operates on a temporary tail, never the live ring.
        const std::size_t scratchSize=static_cast<std::size_t>(count)+1;
        std::array<world::NavCookie,33> localScratch;
        std::vector<world::NavCookie> largeScratch;
        std::span<world::NavCookie> visible;
        if(avoidables&&avoidables->visibilityScratch.size()>=scratchSize)
            visible=avoidables->visibilityScratch.first(scratchSize);
        else if(scratchSize<=localScratch.size())
            visible=std::span(localScratch).first(scratchSize);
        else {
            largeScratch.resize(scratchSize);
            visible=largeScratch;
        }
        std::fill(visible.begin(),visible.end(),world::NavCookie{});
        for(int i=n;i<count;++i)visible[i]=Cookie(ring,i);
        if(avoidables) {
            const auto& velocity=avoidables->self.velocity;
            const float drift=Store(Real(velocity[0])*Real(Float(placed.words[5]))-
                                    Real(velocity[2])*Real(Float(placed.words[4])));
            race_avoidance::HolePunch<Real>(nav,visible.data()+n,count-n,
                Bits(offset),Bits(drift),avoidables->self,avoidables->objects);
        }
        race_avoidance::VisibilityCone<Real>(nav,point,
            std::span<const world::NavCookie>(visible.data()+n,count-n),
            avoidables?&avoidables->self:nullptr);
    });
}

// AIActionRace::CheckOffPath, 414780. A closer legal road outside both the
// authored path and its cookie history switches navigation back to road mode.
// This changes the driver's target, never the physical car's pose.
bool RecoverNativeRaceRoadPath(world::WRoadNav& nav,const float* point,
                              const float* heading,float lookAhead) {
    if(!(nav.field_4c>2)||!nav.movementBindings)return false;
    world::WRoadNav probe{};
    probe.movementBindings=nav.movementBindings;probe.searchBindings=nav.searchBindings;
    probe.navigationMode=2;probe.field_7c=nav.field_7c;probe.laneType=nav.laneType;
    probe.field_51=nav.field_51&&nav.movementBindings->shortcutEnabled(
        nav.movementBindings->sampling.road.records.context);
    probe.field_52=nav.field_52;probe.field_54=nav.field_54;
    probe.field_88=1.f; // WRoadNav::Reset76F3D0, local has no vehicle owner.
    world::InlineCookieTrail trail{};trail.ring.lastIndex=-1;trail.ring.capacity=32;
    probe.cookieTrail=&trail.ring;probe.trailEnabled=1;
    if(!world::WRoadNav::InitializeAtPoint(&probe,point,heading,0,1)||!probe.field_50)return false;
    const auto& source=nav.movementBindings->sampling.road.records;
    const auto* segment=source.segments(source.context)+std::ptrdiff_t(probe.segmentIndex)*22;
    if(segment[10]&1)return false;
    if(NativeRaceTrailContains(nav,unsigned(probe.segmentIndex),false))return false;
    for(int i=0;nav.pathSegments&&i<nav.field_2e0;++i)
        if(nav.pathSegments[i]==unsigned(probe.segmentIndex))return false;
    UpdateNativeRaceRoadVisibility(probe,point);
    if(!(probe.field_4c<nav.field_4c))return false;
    // RecoverOffPath414780 first calls ResetDriveToNavigation422610:
    // reseat this navigator at the physical car, cancel its old search, then
    // snap to an actual selectable lane. Merely changing mode leaves a stale
    // navigator kilometres ahead of an off-road car.
    if(!world::WRoadNav::InitializeAtPoint(&nav,point,heading,0,1.f))return false;
    // Native searches are synchronous; no pending registry entry is owned.
    // CancelPathFinding770060's remaining operation downgrades mode3 to2.
    nav.navigationMode=2;
    nav.SnapToSelectableLane();
    nav.navigationMode=2;
    // RecoverOffPath414780 passes the state slot-B8 heading captured by
    // ReadOffPath, not the physical position used to reseat the navigator.
    nav.Advance(Bits(lookAhead),heading,0);
    UpdateNativeRaceRoadVisibility(nav,point);
    return true;
}

// AIActionRace::UpdateNavigation, 0x414960. The navigator persists ahead of the
// physical car; only its intersection with the moving lookahead circle advances.
float AdvanceNativeRaceLookAhead(world::WRoadNav& nav,const float* point,
                                const float* heading,float reach) {
    if(nav.field_2c0)return 0;
    return math::WithPrecision([&]<class Real>() {
        float offset[3];for(unsigned i=0;i<3;++i)offset[i]=Store(Real(nav.position[i])-Real(point[i]));
        const float xSquare=Store(Real(offset[0])*Real(offset[0]));
        const float zSquare=Store(Real(offset[2])*Real(offset[2]));
        const float squared=Store((Real(offset[1])*Real(offset[1])+Real(xSquare))+Real(zSquare));
        const float distance=Store(Real(nfs::SquareRoot(squared)));
        float velocity[3];std::copy_n(nav.segmentDirection,3,velocity);Normalize<Real>(velocity);
        const Real a=Real(velocity[0])*Real(velocity[0])+Real(velocity[2])*Real(velocity[2]);
        const Real b=Real(2)*(Real(velocity[2])*Real(offset[2])+Real(velocity[0])*Real(offset[0]));
        const float roundedB=Store(b);
        const Real c=(Real(xSquare)+Real(zSquare))-Real(reach)*Real(reach);
        const float discriminant=Store(b*Real(roundedB)-(c*a)*Real(4));
        const float twiceA=Store(a+a);
        if(discriminant>=0&&twiceA>1e-5f) {
            const Real root=(Real(nfs::SquareRoot(discriminant))-Real(roundedB))/Real(twiceA);
            const float roundedRoot=Store(root);
            if(root>Real(0))nav.Advance(Bits(roundedRoot),heading,Bits(reach));
        }
        return distance;
    });
}
}
