#include "game/world/weather/rain_render.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/native_transcendentals.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/render/math.h"
#include <bit>
#include <cstring>
namespace nfs::math {void NormaliseThree(float*,const float*);void CrossIntoFirst(float*,const float*,const float*);}
namespace nfs::world {
namespace {
using math::Calculation;
template<class Real> Calculation R(Calculation x){return math::RoundCalculation<Real>(x);}
template<class Real> float F(Calculation x){return math::StoreCalculation32(R<Real>(x));}
template<class Real> void Spread(RainVertex* vertices,const float* anchor,const float* across,const float* along,unsigned colour,float part,float whole) {
    const auto sx=R<Real>(Calculation(along[0])+across[0]);
    const auto sy=R<Real>(Calculation(along[1])+across[1]);
    const float sz=F<Real>(Calculation(along[2])+across[2]);
    const float dx=F<Real>(Calculation(across[0])-along[0]);
    const float dy=F<Real>(Calculation(across[1])-along[1]);
    const float dz=F<Real>(Calculation(across[2])-along[2]);
    vertices[0]={F<Real>(Calculation(anchor[0])-sx),F<Real>(Calculation(anchor[1])-sy),F<Real>(Calculation(anchor[2])-sz),colour,whole,1};
    vertices[1]={F<Real>(Calculation(dx)+anchor[0]),F<Real>(Calculation(dy)+anchor[1]),F<Real>(Calculation(dz)+anchor[2]),colour,part,1};
    vertices[2]={F<Real>(sx+anchor[0]),F<Real>(sy+anchor[1]),F<Real>(Calculation(sz)+anchor[2]),colour,part,0};
    vertices[3]={F<Real>(Calculation(anchor[0])-dx),F<Real>(Calculation(anchor[1])-dy),F<Real>(Calculation(anchor[2])-dz),colour,whole,0};
}
template<class Real> void Place(RainFrameState& frame,RainScatterState& s,unsigned index,bool lowered,RainRenderEnvironment& e) {
    // 45DA70 keeps the random answer wide until this caller spills it.
    const float reach=math::StoreCalculation32(math::RandomScaledFrom_45d9e0(s.span,&e.randomSeed));
    const float drop=lowered?math::StoreCalculation32(math::RandomScaledFrom_45d9e0(e.curtainHeight,&e.randomSeed)):0;
    const float drift=math::StoreCalculation32(math::RandomScaledFrom_45d9e0(10,&e.randomSeed));
    float toward[3];for(unsigned i=0;i<3;++i)toward[i]=F<Real>(Calculation(s.curtain[1][i])-s.curtain[0][i]);
    math::NormaliseThree(toward,toward);
    const auto dx=R<Real>(Calculation(drift)*s.direction[0]);
    const float dy=F<Real>(Calculation(drift)*s.direction[1]),dz=F<Real>(Calculation(drift)*s.direction[2]);
    const float x=F<Real>(R<Real>(Calculation(toward[0])*reach)+s.curtain[0][0]);
    const float y=F<Real>(R<Real>(Calculation(toward[1])*reach)+s.curtain[0][1]);
    const float stepZ=F<Real>(Calculation(toward[2])*reach),z=F<Real>(Calculation(stepZ)+s.curtain[0][2]);
    float* slot=s.points[frame.front][index*2].value;
    slot[2]=F<Real>(Calculation(z)+dz);slot[0]=F<Real>(dx+x);slot[1]=F<Real>(Calculation(y)+dy);
    if(lowered)slot[2]=F<Real>(Calculation(slot[2])-drop);
    unsigned words[3];std::memcpy(words,slot,12);std::memcpy(s.points[frame.rear][index*2].value,words,12);
}
}
void PublishRainBatch(RainFrameState& frame,RainScatterState& s,RainRenderEnvironment& e) {
    if(!e.enabled||!e.drawRain||e.gameMode!=6||!frame.falling)return;
    PublishFallingRainBatch(frame,e.heading,s.quad[32],e.view,e.texture,e.batches);
}
void PublishFallingRainBatch(RainFrameState& frame,const float heading[3],unsigned colour,
                            unsigned view,void* texture,RainBatchServices& batches) {
    if(!frame.falling)return;
    float placed[4];std::memcpy(placed,heading,12);
    platform::render::Vec3Transform(placed,placed,frame.inverse);
    float* matrix=batches.AllocateMatrix();if(!matrix)return;
    std::memcpy(matrix,frame.basis,64);
    if(!frame.counts[0])return;
    auto vertices=batches.Begin(view,texture,matrix,frame.falling);
    unsigned cursor=0;
    math::WithPrecision([&]<class Real>(){
        for(unsigned i=0;i<frame.drops.size();++i){
            auto& drop=frame.drops[i];
            if(drop.group!=0||drop.state!=0)continue;
            float* head=frame.points[frame.front][i*2].value;
            float* tail=frame.points[frame.rear][i*2].value;
            float along[3];for(unsigned a=0;a<3;++a)along[a]=F<Real>(Calculation(tail[a])-head[a]);
            math::NormaliseThree(along,along);float across[3];math::CrossIntoFirst(across,placed,along);
            const unsigned char again=drop.state;
            const float reach=frame.direction[0];
            const auto spread=R<Real>(Calculation(frame.direction[1])+frame.windLength);
            for(unsigned a=0;a<3;++a){across[a]=F<Real>(Calculation(across[a])*reach);along[a]=F<Real>(Calculation(along[a])*spread);}
            if(again||cursor>=vertices.size())continue;
            const auto portion=R<Real>(Calculation(i%10)*.1f);
            Spread<Real>(&vertices[cursor],head,across,along,colour,F<Real>(portion),F<Real>(Calculation(.1f)+portion));cursor+=4;
        }
    });
    batches.End(cursor);
}
void ProbeRainBoundary(RainScatterState& s,RainRenderEnvironment& e) {
    if(!e.boundaries.FirstAnchor())return;
    math::WithPrecision([&]<class Real>(){
        const float lifted=F<Real>(Calculation(e.heading[1])*4);
        float point[2]{F<Real>(Calculation(e.position[0])-R<Real>(Calculation(e.heading[0])*4)),F<Real>(Calculation(e.position[1])-lifted)};
        GetTrackSegmentNextTo(*s.zone,point,s.edges[0][0],s.edges[0][1]);
        float unused[2]{F<Real>(Calculation(s.edges[0][0][1])-s.edges[0][1][1]),F<Real>(-R<Real>(Calculation(s.edges[0][0][0])-s.edges[0][1][0]))};
        math::NormalisePlanar(unused,unused);
        MostParallelTrackEdge(*s.zone,s.edges[0][0],s.edges[0][1],s.edges[1][0],s.edges[1][1]);
    });
}
void PublishRainFacingSegment(RainScatterState& s,RainScatterState* sink,RainRenderEnvironment& e) {
    const float* anchor=e.boundaries.FirstAnchor();if(!anchor)return;
    math::WithPrecision([&]<class Real>(){
        float bearing[2];std::memcpy(bearing,e.heading,8);math::NormalisePlanar(bearing,bearing);
        const float mx=F<Real>(R<Real>(Calculation(s.edges[0][0][0])+s.edges[0][1][0])*.5f);
        const float my=F<Real>(R<Real>(Calculation(s.edges[0][1][1])+s.edges[0][0][1])*.5f);
        float direction[2]{F<Real>(Calculation(mx)-anchor[0]),F<Real>(Calculation(my)-anchor[1])};math::NormalisePlanar(direction,direction);
        const auto facing=R<Real>(R<Real>(Calculation(bearing[1])*direction[1])+R<Real>(Calculation(direction[0])*bearing[0]));
        if(!sink)return;
        const float raised=F<Real>(Calculation(e.curtainHeight)+anchor[2]);
        const auto& edge=s.edges[facing>0?0:1];
        for(unsigned a=0;a<4;++a){std::memcpy(sink->curtain[a],edge[a&1],8);sink->curtain[a][2]=a<2?raised:anchor[2];}
        const auto x=R<Real>(Calculation(sink->curtain[1][0])-sink->curtain[0][0]);
        const auto y=R<Real>(Calculation(sink->curtain[1][1])-sink->curtain[0][1]);
        const auto z=R<Real>(Calculation(sink->curtain[1][2])-sink->curtain[0][2]);
        sink->span=F<Real>(nfs::SquareRoot(R<Real>(R<Real>(R<Real>(x*x)+R<Real>(z*z))+R<Real>(y*y))));
    });
}
void PlaceRainScatterPoint(RainFrameState& f,RainScatterState& s,unsigned i,bool lowered,RainRenderEnvironment& e){math::WithPrecision([&]<class Real>(){Place<Real>(f,s,i,lowered,e);});}
void RenderRainScatter(RainFrameState& f,RainScatterState& s,float fraction,RainRenderEnvironment& e) {
    if(s.zoneKind>5)return;
    math::WithPrecision([&]<class Real>(){
        const int count=math::IntegerConversion::ToInt32(R<Real>(Calculation(fraction)*200));
        float matrix[16];std::memcpy(matrix,f.basis,64);matrix[12]=matrix[13]=matrix[14]=0;matrix[15]=1;
        float moved[4];platform::render::Vec3Transform(moved,f.wind,matrix);
        const float cx=F<Real>(R<Real>(Calculation(s.bounds[0])+s.bounds[2])*.5f),cy=F<Real>(R<Real>(Calculation(s.bounds[3])+s.bounds[1])*.5f);
        const float farX=F<Real>(R<Real>(Calculation(s.curtain[1][0])+s.curtain[0][0])*.5f),farY=F<Real>(R<Real>(Calculation(s.curtain[1][1])+s.curtain[0][1])*.5f);
        float direction[2]{F<Real>(Calculation(farX)-cx),F<Real>(Calculation(farY)-cy)};math::NormalisePlanar(direction,direction);
        s.direction[0]=direction[0];s.direction[1]=direction[1];s.direction[2]=0;
        float point[2]{F<Real>(Calculation(direction[0])*5),F<Real>(Calculation(direction[1])*5)};
        point[0]=F<Real>(Calculation(point[0])+farX);point[1]=F<Real>(Calculation(point[1])+farY);
        const auto* found=e.boundaries.FindBoundary(point,3);if(found&&found!=s.zone)return;
        for(int i=0;i<count;++i){
            float* last=s.points[f.rear][i*2].value;float* next=s.points[f.front][i*2].value;
            const auto scaledX=R<Real>(Calculation(f.weights[1])*f.driftVelocity[0]);
            const float scaledY=F<Real>(Calculation(f.weights[1])*f.driftVelocity[1]),scaledZ=F<Real>(Calculation(f.weights[1])*f.driftVelocity[2]);
            const auto* jitter=f.gusts[i%10];
            const auto jitterX=R<Real>(scaledX+jitter[0]),jitterY=R<Real>(Calculation(scaledY)+jitter[1]);const float jitterZ=F<Real>(Calculation(scaledZ)+jitter[2]);
            const auto carriedX=R<Real>(Calculation(moved[0])+last[0]);const float carriedY=F<Real>(Calculation(moved[1])+last[1]),carriedZ=F<Real>(Calculation(moved[2])+last[2]);
            const float x=F<Real>(carriedX+jitterX);next[0]=x;
            const float y=F<Real>(Calculation(carriedY)+jitterY);next[1]=y;
            const float z=F<Real>(Calculation(carriedZ)+jitterZ);next[2]=z;
            if(z<s.curtain[3][2]||z>s.curtain[0][2]){Place<Real>(f,s,i,false,e);continue;}
            float trail[3]{F<Real>(Calculation(last[0])-x),F<Real>(Calculation(last[1])-y),F<Real>(Calculation(last[2])-z)};math::NormaliseThree(trail,trail);
            float side[3];math::CrossIntoFirst(side,e.heading,trail);
            const auto width=R<Real>(Calculation(f.direction[0])+f.direction[0]),length=R<Real>(Calculation(f.windLength)+f.direction[1]);
            for(unsigned a=0;a<3;++a){side[a]=F<Real>(Calculation(side[a])*width);trail[a]=F<Real>(Calculation(trail[a])*length);}
            float corners[4][3];const auto sz=R<Real>(Calculation(side[2])+trail[2]);
            const float sums[3]{F<Real>(Calculation(trail[0])+side[0]),F<Real>(Calculation(side[1])+trail[1]),F<Real>(sz)};
            for(unsigned a=0;a<3;++a){
                corners[0][a]=F<Real>(Calculation(next[a])-(a==2?sz:Calculation(sums[a])));
                const auto diff=R<Real>(Calculation(side[a])-trail[a]),reverse=R<Real>(Calculation(trail[a])-side[a]);
                corners[1][a]=F<Real>((a?Calculation(F<Real>(diff)):diff)+next[a]);
                corners[3][a]=F<Real>((a?Calculation(F<Real>(reverse)):reverse)+next[a]);
                corners[2][a]=F<Real>(Calculation(sums[a])+next[a]);
            }
            for(unsigned a=0;a<4;++a)std::memcpy(s.quad+a*4,corners[a],12);
            render::PublishRecordQuad(e.quads,s.quad,e.texture,e.quads.matrices.defaultWorld);
        }
    });
}
}
