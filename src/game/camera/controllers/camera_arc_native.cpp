#include "game/camera/controllers/camera_arc_native.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <cstring>

namespace nfs::camera {
namespace {
using math::Calculation;
using math::StoreCalculation32;
template<class Real> struct ArcOperation {
    ArcOperation(ArcClearanceArguments& arguments,ArcAttributeServices& services,
                 const world::WorldQueryScene& world)
        :incoming(arguments),attributes(services),scene(world),source(arguments.source) {}
    ArcClearanceArguments& incoming;
    ArcAttributeServices& attributes;
    const world::WorldQueryScene& scene;
    ArcSource* const source;
    ArcHolder* holder;
    ArcMover* mover;
    ArcParts* parts;
    const void* fetched;
    int steps;
    float rated,centre[3]{},point[3],anchor[4],fall[3],arc[3];
    world::WWorldPos plane;
    float gathered,best,stride,walked,back;
    int taken;
    ArcAttributeLease owned{},tuned{};
    unsigned credits=0;
    float answer=0;

    static Calculation R(Calculation value) { return math::RoundCalculation<Real>(value); }
    static Calculation Add(Calculation a,Calculation b) { return R(a+b); }
    static Calculation Sub(Calculation a,Calculation b) { return R(a-b); }
    static Calculation Mul(Calculation a,Calculation b) { return R(a*b); }
    static Calculation Div(Calculation a,Calculation b) { return R(a/b); }

    bool Resolve() {
        holder=source->Holder();
        if(!holder) return false;
        mover=source->FindMover();
        if(!mover) return false;
        const Calculation rate=holder->Rate();
        rated=StoreCalculation32(rate);
        if(rate<10.0f) return false;
        steps=math::IntegerConversion::ToInt32(Mul(Mul(rated,incoming.span),0x1.555556p-2f));
        if(steps<1) return false;
        parts=source->FindParts();
        if(!parts) return false;
        fetched=nullptr;
        return source->FindAttributes(fetched);
    }
    void Centre() {
        unsigned index=0;
        if(parts->Count()) do {
            const float* const spot=parts->Element(index);
            std::memcpy(point,spot,12);
            const float carried=StoreCalculation32(-parts->Weight(index));
            const float* const along=mover->Along();
            ++index;
            const Calculation x=Add(Mul(carried,along[0]),point[0]);
            const Calculation y=Add(Mul(carried,along[1]),point[1]);
            point[2]=StoreCalculation32(Add(Mul(carried,along[2]),point[2]));
            centre[0]=StoreCalculation32(Add(Mul(x,0.25f),centre[0]));
            centre[1]=StoreCalculation32(Add(Mul(y,0.25f),centre[1]));
            centre[2]=StoreCalculation32(Add(Mul(point[2],0.25f),centre[2]));
        } while(index<parts->Count());
        std::memcpy(anchor,mover->Anchor(),16);
    }
    void Ground() {
        ArcSource* const freshSource=incoming.source;
        const world::WWorldPos* const borrowed=freshSource->GroundPlane();
        std::memcpy(&plane,borrowed,sizeof plane);
        plane.field_34_bits=0x40800000u;
        Calculation clearance=Sub(centre[1],world::WorldPositionHeight(plane,centre));
        if(clearance<0) clearance=0;
        gathered=StoreCalculation32(clearance);
        best=StoreCalculation32(clearance);
        stride=StoreCalculation32(Div(incoming.span,steps));
        walked=clearance>0 ? stride : 0;
        back=clearance>0 ? -stride : 0;
    }
    void Bind() {
        owned=attributes.CopyPhysicsVehicle(fetched);
        credits=1;
        const void* const value=attributes.ValueOrDefault(owned,0xafa210f0u,12);
        tuned=attributes.BindTuned(value);
        credits=2;
    }
    void Seed() {
        // 66bae0 reads the tuned base's scalar at +0x68 and multiplies by
        // the argument and the external shared 2000-unit conversion.
        const float pull=StoreCalculation32(-Mul(Mul(rated,*tuned.scale),2000.0f));
        const float lift=StoreCalculation32(Div(pull,holder->Reach()));
        const float fallen=StoreCalculation32(Add(mover->Pull(),lift));
        fall[0]=0; fall[1]=fallen; fall[2]=0;
        std::memcpy(point,holder->Launch(),12);
        for(unsigned i=0;i<3;++i) arc[i]=StoreCalculation32(Add(Mul(point[i],0.5f),centre[i]));
    }
    bool ClearFirstSegment() {
        float segment[8];
        std::memcpy(segment,centre,12); segment[3]=1;
        std::memcpy(segment+4,arc,12); segment[7]=1;
        world::CollisionContact contact{};
        world::CheckWorldSegment(scene,0,segment,contact,2);
        return contact.kind==0;
    }
    void Walk() {
        taken=1;
        for(int step=1;step<steps;++step) {
            const Calculation raised=Sub(math::IntegerFloatProduct<Real>(step,stride),back);
            walked=StoreCalculation32(raised);
            const Calculation half=Mul(raised,0.5f);
            const Calculation x=Add(Mul(fall[0],half),point[0]);
            arc[1]=StoreCalculation32(Add(Mul(fall[1],half),point[1]));
            arc[2]=StoreCalculation32(Add(Mul(fall[2],half),point[2]));
            arc[0]=StoreCalculation32(Add(Mul(x,walked),centre[0]));
            arc[1]=StoreCalculation32(Add(Mul(arc[1],walked),centre[1]));
            arc[2]=StoreCalculation32(Add(Mul(arc[2],walked),centre[2]));
            const bool stood=world::UpdateWorldPosition(plane,scene,arc,anchor,true,false,1);
            if(stood && (plane.field_30_bits&1u) && !(anchor[1]<0.5f)) {
                const float rise=StoreCalculation32(Sub(arc[1],world::WorldPositionHeight(plane,arc)));
                if(!(rise>0)) break;
                gathered=StoreCalculation32(Add(rise,gathered));
                // Original Larger chooses its second argument when unordered.
                best=best>rise ? best : rise;
            }
            taken=step+1;
        }
    }
    void Publish() {
        float* const peak=incoming.peak;
        if(peak) std::memcpy(peak,&best,4);
        float* const reached=incoming.reached;
        if(reached) std::memcpy(reached,&walked,4);
        answer=StoreCalculation32(Div(gathered,taken));
    }
    void Release() {
        if(credits==2) { credits=1; attributes.Release(tuned); }
        if(credits==1) { credits=0; attributes.Release(owned); }
    }
    void Run() {
        if(!Resolve()) return;
        Centre(); Ground(); Bind(); Seed();
        if(!ClearFirstSegment()) return;
        Walk(); Publish();
    }
};
} // namespace
float MeasureCameraArc(ArcClearanceArguments& incoming,ArcAttributeServices& attributes,
                       const world::WorldQueryScene& scene) {
    return math::WithPrecision([&]<class Real>() {
        ArcOperation<Real> operation{incoming,attributes,scene};
        try { operation.Run(); }
        catch(...) { operation.Release(); throw; }
        operation.Release();
        return operation.answer;
    });
}
} // namespace nfs::camera
