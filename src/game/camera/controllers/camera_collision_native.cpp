#include "game/camera/controllers/camera_collision.h"
#include "game/camera/controllers/camera_aim_frame.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/native_transcendentals.h"
#include "game/math/vectors/vector_arithmetic.h"
#include "game/math/vectors/vector_transform.h"
#include "game/math/vectors/vector_middle.h"
#include "game/world/collision/collision_computations.h"
#include <bit>
#include <cmath>
#include <cstring>

namespace nfs::camera {
void* InvertRigidTransform_6bde60(void*, const void*);
namespace {
using math::Calculation;
using math::StoreCalculation32;
template<class Real> struct Arithmetic {
    static Calculation R(Calculation value) { return math::RoundCalculation<Real>(value); }
    static Calculation Add(Calculation a, Calculation b) { return R(a+b); }
    static Calculation Sub(Calculation a, Calculation b) { return R(a-b); }
    static Calculation Mul(Calculation a, Calculation b) { return R(a*b); }
    static Calculation Div(Calculation a, Calculation b) { return R(a/b); }
    static Calculation Root(Calculation a) { return R(nfs::SquareRoot(a)); }
};
void RawCopy(float& out, const float& in) { std::memcpy(&out, &in, sizeof out); }
void ToWorld(float* out, const float* point) {
    const float x=point[0], z=point[2];
    out[0]=StoreCalculation32(-Calculation(point[1]));
    RawCopy(out[1],z); RawCopy(out[2],x);
}

template<class Real> Calculation Probe(ClearanceScene* const volatile& scene,
                                       const float* const volatile& actualPoint) {
    using A=Arithmetic<Real>;
    ClearanceNode* const sentinel=scene->head;
    ClearanceNode* node=sentinel->next;
    if(node==sentinel) return 0;
    const float* const point=actualPoint;
    do {
        ClearanceShape* const shape=node->shape;
        alignas(16) float raw[16],placed[16],inverse[16],extent[4],local[4],world[4];
        shape->WriteTransform(raw);
        math::PermuteMatrixAxes(placed,raw);
        const float across=StoreCalculation32(A::Sub(placed[12],point[0]));
        const Calculation along=A::Sub(placed[13],point[1]);
        const float keptAlong=StoreCalculation32(along);
        const float flat=StoreCalculation32(A::Add(A::Mul(along,keptAlong),A::Mul(across,across)));
        const float rise=StoreCalculation32(A::Sub(placed[14],point[2]));
        shape->WriteExtents(extent);
        constexpr float margin=0.85f; // 0x89460c
        const Calculation depth=A::Add(extent[2],margin),width=A::Add(extent[0],margin);
        const float height=StoreCalculation32(A::Add(extent[1],margin));
        const float widthSquared=StoreCalculation32(A::Mul(width,width));
        const float depthSquared=StoreCalculation32(A::Mul(depth,depth));
        const Calculation wideReach=A::Root(A::Add(widthSquared,depthSquared));
        const float reach=StoreCalculation32(wideReach);
        if(A::Mul(wideReach,reach)>flat && A::Add(height,height)>std::fabs(rise)) {
            InvertRigidTransform_6bde60(inverse,placed);
            math::eMulVector3(local,inverse,point);
            const Calculation x2=A::Mul(local[0],local[0]),y2=A::Mul(local[1],local[1]);
            // Native 47c36a..3a3 divides Y^4 by width^4 and X^4 by depth^4.
            const Calculation quartic=A::Add(A::Div(A::Mul(y2,y2),A::Mul(widthSquared,widthSquared)),
                                               A::Div(A::Mul(x2,x2),A::Mul(depthSquared,depthSquared)));
            if(quartic<1) {
                const Calculation cap=A::Mul(A::Root(A::Root(A::Sub(1,quartic))),height);
                if(cap>local[2]) {
                    local[2]=StoreCalculation32(cap);
                    math::eMulVector3(world,placed,local);
                    const Calculation reply=A::Sub(world[2],point[2]);
                    return reply>reach ? 0 : reply;
                }
            }
        }
        node=node->next;
    } while(node!=scene->head);
    return 0;
}
template<class Real> bool Settle(GroundSettlementHistory& history,
        GroundSettlementArguments& incoming,ClearanceScene* const volatile& scene) {
    using A=Arithmetic<Real>;
    alignas(16) float frame[16];
    InvertRigidTransform_6bde60(frame,incoming.transform);
    float origin; RawCopy(origin,frame[14]);
    const float* const motion=incoming.planarMotion;
    const float* const point=incoming.point;
    const float* const eye=frame+12;
    bool moved=false;
    for(unsigned steps=0;;) {
        const Calculation clearance=Probe<Real>(scene,eye);
        if(steps>=16 || !(clearance>0)) break;
        frame[14]=StoreCalculation32(A::Add(frame[14],clearance));
        moved=true; ++steps;
        Probe<Real>(scene,eye);
    }
    float* const matrix=incoming.transform;
    Calculation drop=A::Sub(frame[14],origin);
    const Calculation dot=A::Add(A::Add(A::Mul(history.previousAxis[2],matrix[2]),
                A::Mul(history.previousAxis[1],matrix[1])),A::Mul(matrix[0],history.previousAxis[0]));
    unsigned rawX; std::memcpy(&rawX,matrix,4);
    const float y=StoreCalculation32(Calculation(matrix[1])),z=StoreCalculation32(Calculation(matrix[2]));
    std::memcpy(const_cast<float*>(&history.previousAxis[0]),&rawX,4);
    history.previousAxis[1]=y; history.previousAxis[2]=z;
    const Calculation speed=A::Root(A::Add(A::Mul(motion[0],motion[0]),A::Mul(motion[1],motion[1])));
    if(speed<1 && dot>0.9f && drop<history.previousDrop) drop=history.previousDrop;
    history.previousDrop=StoreCalculation32(drop);
    const float middle=StoreCalculation32(A::Mul(A::Add(drop,history.filteredDrop),0.5f));
    history.filteredDrop=StoreCalculation32(A::Add(A::Sub(drop,middle),history.filteredDrop));
    frame[14]=StoreCalculation32(A::Add(middle,origin));
    float shifted[4]; math::eMulVector3(shifted,matrix,point);
    if(shifted[2]<=0) return false; // unordered follows the positive branch
    float* const transform=incoming.transform;
    const Calculation reciprocal=A::Div(1,shifted[2]);
    float offset[2]{StoreCalculation32(A::Mul(shifted[0],reciprocal)),
                    StoreCalculation32(A::Mul(reciprocal,shifted[1]))};
    ReaimCameraTransform(nullptr,transform,frame+12,point,offset);
    return moved;
}
struct EyeQueryContext {
    volatile float& sweepHistory;
    const volatile unsigned short& sweepCount;
    const world::WorldQueryScene& collisionScene;
    EyePlacementContext* streaming;
    bool tunnel;
};
template<class Real> bool Sweep(EyeQueryContext& context,const float* from,const float* to,float* answer) {
    using A=Arithmetic<Real>;
    const Calculation raw=A::Mul(context.sweepCount,std::bit_cast<float>(0x38a49249u));
    const float scaled=StoreCalculation32(raw);
    const float weight=raw>1 ? (scaled>1.5f ? 1.5f : scaled) : 1;
    float delta[3];
    delta[0]=StoreCalculation32(A::Sub(from[0],to[0]));
    delta[1]=StoreCalculation32(A::Sub(from[1],to[1]));
    const Calculation deltaZ=A::Sub(from[2],to[2]);
    delta[2]=StoreCalculation32(deltaZ);
    const Calculation wideLength=A::Root(A::Add(A::Add(A::Mul(deltaZ,deltaZ),
                A::Mul(delta[1],delta[1])),A::Mul(delta[0],delta[0])));
    const float length=StoreCalculation32(wideLength);
    if(wideLength<0.001f) return false;
    const Calculation reciprocal=A::Div(1,length);
    const float direction[3]{StoreCalculation32(A::Mul(delta[0],reciprocal)),
        StoreCalculation32(A::Mul(delta[1],reciprocal)),StoreCalculation32(A::Mul(deltaZ,reciprocal))};
    const float up[3]{0,0,1}; float side[3];
    math::CrossIntoFirst(side,up,direction);
    const float reach=StoreCalculation32(A::Mul(A::Mul(weight,length),0.44f));
    float probes[2][4];
    math::MultiplyAdd3IntoFirst(probes[0],delta,side,reach);
    math::MultiplyAdd3IntoFirst(probes[1],delta,side,-reach);
    float best=0; bool struck=false;
    for(unsigned turn=0;turn<2;++turn) {
        float along[3],start[3],segment[8];
        math::NormaliseThree(along,probes[turn]);
        math::MultiplyAdd3IntoFirst(start,to,along,-0.9f);
        ToWorld(segment,from); ToWorld(segment+4,start);
        world::CollisionContact result{};
        struck=world::CheckWorldSegment(context.collisionScene,0,segment,result,2);
        if(!struck) continue;
        const float* const hit=reinterpret_cast<const float*>(result.point.data());
        const float* const normal=reinterpret_cast<const float*>(result.normal.data());
        const float place[3]{hit[2],StoreCalculation32(-Calculation(hit[0])),hit[1]};
        // 470f03 publishes the dot before both distance calls. FABS later
        // reloads that F32 slot, rather than retaining its wide expression.
        const float leaning=StoreCalculation32(A::Add(A::Add(A::Mul(normal[1],direction[2]),
                A::Mul(-Calculation(normal[0]),direction[1])),A::Mul(normal[2],direction[0])));
        const float span=StoreCalculation32(math::Distance3(from,start));
        const Calculation depth=A::Sub(span,math::Distance3(from,place));
        const Calculation straight=std::fabs(leaning);
        const Calculation worth=A::Mul(depth,A::Add(A::Mul(A::Sub(1,straight),0.6f),1));
        if(worth>best) best=StoreCalculation32(worth);
    }
    const Calculation settled=A::Mul(A::Add(best,context.sweepHistory),0.5f);
    context.sweepHistory=StoreCalculation32(A::Add(A::Sub(best,settled),context.sweepHistory));
    float heldX=0,heldY=0; Calculation heldZ=0;
    if(settled>0) {
        heldX=StoreCalculation32(A::Mul(direction[0],settled));
        heldY=StoreCalculation32(A::Mul(direction[1],settled));
        heldZ=A::Mul(settled,direction[2]);
    }
    answer[0]=heldX; answer[2]=StoreCalculation32(heldZ); answer[1]=heldY; answer[3]=0;
    return struck;
}
template<class Real> unsigned char PlaceEye(EyeQueryContext& context,EyePlacementArguments& incoming) {
    using A=Arithmetic<Real>;
    alignas(16) float inverse[16];
    InvertRigidTransform_6bde60(inverse,incoming.transform);
    float* const eye=inverse+12;
    const float* const target=incoming.target;
    // Sweep publishes its complete XYZW result, including the zero W.
    float candidate[3],displacement[4]{},normal[4],worldPoint[3];
    for(unsigned i=0;i<3;++i) candidate[i]=StoreCalculation32(A::Mul(eye[i],0.5f));
    math::MultiplyAdd3IntoFirst(candidate,candidate,target,0.5f);
    const Calculation radius=A::Mul(A::Add(math::Distance3(target,eye),1),0.5f);
    normal[0]=StoreCalculation32(radius);
    if(radius>std::bit_cast<float>(0x41c73333u)) normal[0]=std::bit_cast<float>(0x41c73333u);
    float centre[3]; ToWorld(centre,candidate);
    if(context.streaming) world::RefreshColliderQuery(context.streaming->collider,centre,normal[0],true);
    ToWorld(worldPoint,eye);
    const bool displaced=Sweep<Real>(context,target,eye,displacement);
    eye[0]=StoreCalculation32(A::Add(eye[0],displacement[0]));
    eye[1]=StoreCalculation32(A::Add(eye[1],displacement[1]));
    eye[2]=StoreCalculation32(A::Add(eye[2],displacement[2]));
    const bool tunnel=context.streaming?context.streaming->services.InTunnel(context.streaming->subject):context.tunnel;
    ToWorld(worldPoint,eye);
    if(!tunnel) {
        const Calculation floor=A::Add(target[2],0.5f);
        if(eye[2]<floor) worldPoint[1]=StoreCalculation32(floor);
    }
    world::WWorldPos surface{};
    surface.field_34_bits=0x3ccccccdu;
    // Original 789c90 with a collider selects its triangle-group query.
    world::RefreshWorldSpan(surface,context.collisionScene.triangleGroups,worldPoint,true);
    if(surface.field_30_bits&1u) {
        world::PublishUprightNormal(&surface,normal);
        const Calculation height=world::PlaneHeight(normal,reinterpret_cast<const float*>(&surface),worldPoint);
        const Calculation lower=A::Add(height,0.25f);
        if(eye[2]<lower) eye[2]=StoreCalculation32(lower);
        if(tunnel) {
            const Calculation upper=A::Add(height,4.5f);
            if(eye[2]>upper) eye[2]=StoreCalculation32(upper);
        }
    }
    float* const transform=incoming.transform;
    float localTarget[4]; math::eMulVector3(localTarget,transform,target);
    if(localTarget[2]<=0) return 0;
    const Calculation reciprocal=A::Div(1,localTarget[2]);
    normal[0]=StoreCalculation32(A::Mul(localTarget[0],reciprocal));
    normal[1]=StoreCalculation32(A::Mul(reciprocal,localTarget[1]));
    ReaimCameraTransform(nullptr,transform,eye,target,normal);
    return displaced;
}
} // namespace

Calculation ProbeCameraClearance(ClearanceScene* const volatile& scene,const float* const volatile& point) {
    return math::WithPrecision([&]<class Real>(){return Probe<Real>(scene,point);});
}
bool SettleCameraGround(GroundSettlementHistory& history,GroundSettlementArguments& incoming,
                        ClearanceScene* const volatile& scene) {
    return math::WithPrecision([&]<class Real>(){return Settle<Real>(history,incoming,scene);});
}
bool SweepCameraAside(EyePlacementContext& context,const float* from,const float* to,float* answer) {
    EyeQueryContext query{context.sweepHistory,context.sweepCount,context.collisionScene,&context,false};
    return math::WithPrecision([&]<class Real>(){return Sweep<Real>(query,from,to,answer);});
}
unsigned char PlaceCameraEye(EyePlacementContext& context,EyePlacementArguments& incoming) {
    EyeQueryContext query{context.sweepHistory,context.sweepCount,context.collisionScene,&context,false};
    return math::WithPrecision([&]<class Real>(){return PlaceEye<Real>(query,incoming);});
}
unsigned char PlaceCameraEyeInResidentScene(volatile float& history,
        const volatile unsigned short& count,const world::WorldQueryScene& scene,
        bool tunnel,EyePlacementArguments& incoming) {
    EyeQueryContext query{history,count,scene,nullptr,tunnel};
    return math::WithPrecision([&]<class Real>(){return PlaceEye<Real>(query,incoming);});
}
Calculation CameraGroundHeight(const world::WorldQueryScene& scene,const volatile int& flowState,
                                const float* point) {
    if(flowState!=6) return 0;
    float query[4],height=0;
    math::WithPrecision([&]<class Real>() {
        ToWorld(query,point);
        query[1]=StoreCalculation32(Arithmetic<Real>::Add(point[2],4.0f));
    });
    query[3]=0;
    if(world::WorldHeightAtPoint(scene,query,&height,nullptr)) return height;
    return *static_cast<const volatile float*>(point+2);
}
Calculation CameraHeightAboveReference(const world::WorldQueryScene& scene,const volatile int& flowState,
        const volatile float& reference,const float* point) {
    const Calculation ground=CameraGroundHeight(scene,flowState,point);
    if(!(ground>0)) return 0;
    return math::WithPrecision([&]<class Real>(){return Arithmetic<Real>::Sub(ground,reference);});
}
void SampleCameraReference(volatile float& reference,GroundReferenceServices& services,
        const world::WorldQueryScene& scene,const volatile int& flowState) {
    reference=0;
    const void* const world=services.CinematicWorld();
    if(!world) return;
    const void* const target=services.Target(world);
    if(!target || !services.Ready(target)) return;
    const float* const point=services.BodyPosition(target);
    reference=StoreCalculation32(CameraGroundHeight(scene,flowState,point));
}
} // namespace nfs::camera
