#include "platform/fp_environment.h"
#include "game/car/vehicles/native_dragster_damage.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/input/native_driving_input.h"
#include "game/render/lighting/vehicle_flare_trail.h"
#include "game/math/scalar/interval.h"
#include "game/car/damage/damage_gameplay.h"
#include "game/math/geometry/geometry_kernels.h"
#include "game/car/physics/native_collision_body.h"
#include "game/sim/clock.h"
#include "game/car/physics/vehicle_world_contact.h"
#include "game/car/vehicles/native_vehicle_lights.h"
#include "game/car/vehicles/native_driving_engine.h"
#include "game/car/vehicles/native_driving_steering.h"
#include "game/car/vehicles/vehicle_speed.h"
#include "game/car/suspension/simple_drive_torque.h"
#include "game/car/suspension/ackerman.h"
#include "game/attrib/images/native_driving_attributes.h"
#include "game/car/physics/rigidbody.h"
#include "game/car/physics/rigidbody_frame.h"
#include "game/car/physics/staged_body_motion.h"
#include <optional>
#include "game/car/physics/rigidbody_primitives.h"
#include "game/car/physics/rigidbody_world_collision.h"
#include "game/car/physics/inertia_tensor.h"
#include "game/car/physics/object_collision.h"
#include "game/car/physics/collision_frame_builder.h"
#include "game/car/physics/pair_contact_solver.h"
#include "game/car/physics/body_separation.h"
#include "game/car/suspension/chassis.h"
#include "game/car/suspension/chassis_balance.h"
#include "game/car/suspension/chassis_jump_stabilizer.h"
#include "game/car/suspension/suspension_step.h"
#include "game/car/suspension/suspension_drive_torque_internal.h"
#include "game/car/suspension/suspension_progressive_wheel_forces_internal.h"
#include "game/car/suspension/suspension_spline_forces_internal.h"
#include "game/car/suspension/progressive_wheel_body.h"
#include "game/car/suspension/wheel_contact_environment.h"
#include "game/car/suspension/suspension_wheel.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/legacy/tyre_forces.h"
#include "game/math/legacy/racer_tyre_response.h"
#include "game/math/transforms/transform.h"
#include "game/math/scalar/tableangle.h"
#include "game/math/scalar/inverse_trigonometry.h"
#include "game/math/legacy/geometry_extra.h"
#include "game/math/vectors/vector_middle.h"
#include "game/math/vectors/vector_normalization.h"
#include "game/math/vectors/vector_products.h"
#include "game/file/archives/resource_bundle.h"
#include "game/file/archives/shared_immutable_resource.h"
#include "core/hash.h"
#include "game/world/collision/native_track_collision.h"
#include "game/ai/racing/potential_numeric_leaves.h"
#include "game/ai/vehicles/simple_vehicle_physics.h"
#include <cctype>
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>

namespace nfs::car {
namespace {
using Ref = attrib::ReferenceKey;
unsigned Word(const void* p) { unsigned value; std::memcpy(&value,p,4); return value; }
float Float(const void* p) { return std::bit_cast<float>(Word(p)); }
void Identity(float* p) { for(unsigned i=0;i<16;++i) p[i]=i%5==0?1.f:0.f; }
template<class T> const unsigned* Words(T* p) { return reinterpret_cast<const unsigned*>(p); }
bool FindCollisionExtents(std::span<const std::uint8_t> chunks,std::size_t offset,
                          unsigned key,float* extents,float* pivot,std::span<const unsigned char>& records,bool physics=false) {
    for(std::size_t p=0;p+8<=chunks.size();) {
        const unsigned tag=Word(chunks.data()+p),length=Word(chunks.data()+p+4);
        if(length>chunks.size()-p-8) return false;
        const auto payload=chunks.subspan(p+8,length);
        if(physics) {
            // 6870E0 aligns each physics subchunk's data after its header.
            const auto padding=(0-(offset+p+8))&std::size_t(15);
            if(padding<=payload.size() && payload.size()-padding>=0x40) {
                const auto* data=payload.data()+padding;
                if(Word(data)==key && Word(data+4)>0) {
                    const unsigned count=Word(data+4);
                    if(count>(payload.size()-padding-16)/0x30)return false;
                    records={data+16,std::size_t(count)*0x30};
                    // 6898xx passes collection+10 as PVehicle.field_178;
                    // 685240 reads its three signed bounds at +10, in metres.
                    for(unsigned i=0;i<3;++i) {
                        std::int16_t value;std::memcpy(&value,data+0x20+i*2,2);
                        math::WithPrecision([&]<class Real>() {extents[i]=Real(value)*.001f;});
                        std::memcpy(&value,data+0x28+i*2,2);
                        math::WithPrecision([&]<class Real>() {pivot[i]=Real(value)*.001f;});
                    }
                    return extents[0]>0 && extents[1]>0 && extents[2]>0;
                }
            }
        } else if(tag==0x8003b900u) {
            if(FindCollisionExtents(payload,offset+p+8,key,extents,pivot,records,true)) return true;
        } else if(tag&0x80000000u) {
            if(FindCollisionExtents(payload,offset+p+8,key,extents,pivot,records)) return true;
        }
        p+=8+length;
    }
    return false;
}
struct VehicleCollisionPrimitive {
    RigidBodyPrimitive primitive{};
    unsigned surfaceKey=0;
};
short PackedShort(const unsigned char* source) {
    short value;
    std::memcpy(&value,source,2);
    return value;
}
// Collection::SubmitRun672050 / AddNode66A890, followed by the rigid-body
// collector6A6DA0. This owns decoded values; no serialized pointer is fixed up.
bool DecodeVehicleCollisionGeometry(std::span<const unsigned char> records,
                                   const float* padding,unsigned fallbackSurface,
                                   std::vector<VehicleCollisionPrimitive>& result,
                                   std::string& error) {
    if(records.size()<0x30) {
        error="truncated vehicle collision root";
        return false;
    }
    result.clear();
    const auto offer=[&](const unsigned char* node,bool expanded) {
        const unsigned flags=static_cast<unsigned short>(PackedShort(node+0x0e));
        if(expanded && (flags&0x20u))return;
        if(!(flags&0x0eu))return;
        const unsigned kind=(flags&0x40u)?1u:(flags&0x80u)?2u:0u;
        if(!kind)return;
        unsigned mask=(flags&1u)?8u:0u;
        if(flags&8u)mask|=4u;
        if(flags&2u)mask|=1u;
        if(flags&4u)mask|=2u;
        float dimensions[3],offset[3];
        unsigned orientation[4];
        math::WithPrecision([&]<class Real>() {
            for(unsigned i=0;i<3;++i) {
                dimensions[i]=Real(PackedShort(node+0x10+i*2))*.001f;
                offset[i]=expanded?float(Real(PackedShort(node+8+i*2))*.001f):0.f;
            }
            for(unsigned i=0;i<4;++i) {
                const float component=expanded?float(Real(PackedShort(node+i*2))*.00003051851f):float(i==3);
                orientation[i]=std::bit_cast<unsigned>(component);
            }
            if(kind==1) {
                for(unsigned i=0;i<3;++i)dimensions[i]=Real(dimensions[i])+padding[i];
            }
        });
        if(kind==2) {
            std::fill_n(dimensions,3,Float(node+0x20));
            std::fill_n(orientation,3,0u);
            orientation[3]=0x3f800000u;
            mask|=0x10u;
        }
        const unsigned surface[2]{};
        const unsigned context[1]{Word(node+0x28)};
        VehicleCollisionPrimitive shape;
        shape.primitive.Initialize({dimensions,offset,surface,kind,orientation,mask,context});
        shape.surfaceKey=Word(node+0x24);
        if(!shape.surfaceKey)shape.surfaceKey=fallbackSurface;
        // AddPrimitive68Bxxx inserts spheres at the head and boxes at the tail.
        if(kind==2)result.insert(result.begin(),shape);
        else result.push_back(shape);
    };
    const auto* root=records.data();
    const unsigned count=root[0x16];
    const int first=PackedShort(root+0x1e);
    if(count && first>=0) {
        if(std::size_t(first)>records.size()/0x30 || count>records.size()/0x30-std::size_t(first)) {
            error="vehicle collision run exceeds authored records";
            return false;
        }
        for(unsigned i=0;i<count;++i)offer(root+(unsigned(first)+i)*0x30,true);
    }
    if(result.empty())offer(root,false);
    error.clear();
    return true;
}
void LinkVehicleCollisionGeometry(RigidBody& body,RigidBodyState& physical,
                                 std::vector<VehicleCollisionPrimitive>& shapes) {
    auto* sentinel=reinterpret_cast<RigidBodyPrimitive*>(&body.geometryList);
    body.geometryList.next=body.geometryList.previous=sentinel;
    body.broadphaseRadius=0;
    body.primitiveCount=0;
    for(auto& shape:shapes) {
        auto& primitive=shape.primitive;
        auto* tail=static_cast<RigidBodyPrimitive*>(body.geometryList.previous);
        primitive.previous=tail;
        primitive.next=sentinel;
        if(tail==sentinel)body.geometryList.next=&primitive;
        else tail->next=&primitive;
        body.geometryList.previous=&primitive;
        math::WithPrecision([&]<class Real>() {
            const auto square=[](const float* vector) {
                return float((Real(vector[0])*vector[0]+Real(vector[1])*vector[1])+Real(vector[2])*vector[2]);
            };
            const float far=std::sqrt(square(primitive.offset));
            const auto reach=Real(std::sqrt(square(primitive.dimensions)))+far;
            if(!(Real(body.broadphaseRadius)>reach))body.broadphaseRadius=float(reach);
        });
        ++body.primitiveCount;
        reinterpret_cast<const math::Matrix4*>(physical.basis)->Rotate(primitive.offset,primitive.previousCenter);
        math::WithPrecision([&]<class Real>() {
            for(unsigned i=0;i<3;++i)primitive.previousCenter[i]=Real(primitive.previousCenter[i])+physical.position[i];
        });
    }
}
}
struct NativeDrivingVehicle::Impl final : ProgressiveWheelSetup, WheelSurfaceSource,
                                         RacerStepOwner, SimpleStepOwner, VehicleSpeedSource, JumpStabilizerPose, SplineStepControls {
    attrib::NativeDrivingAttributes attributes;
    std::array<float,4> skidWidths{};
    std::shared_ptr<const file::ResourceBundle> collisionBounds;
    attrib::NativeDrivingRecord defaultTrafficInduction;
    RigidBody body{};
    RigidBodyState physical{},*current=&physical;
    std::array<std::array<unsigned,0x60>,4> wheelWords{};
    std::array<std::array<unsigned,0x60>,4> scriptedWheelWords{};
    RacerWheelSuspension suspension{};
    SimpleWheelSuspension simpleSuspension{};
    SimpleDriveTorque simpleDrive{};
    struct SimpleTorquePort : SimpleDriveInput { Impl* owner=nullptr; } simpleTorqueInput{};
    VehicleSpeedState vehicleSpeed{};
    ChassisStateScalar simpleAirborne{},simpleRest{};
    DrivingSuspension suspensionKind=DrivingSuspension::Racer;
    DrivingSuspension playerSuspension=DrivingSuspension::Racer;
    bool playerAIControlled=false;
    void ResetSimpleContacts();
    void ConfigureWheelVariant(unsigned,DrivingSuspension);
    void MatchSuspensionSpeed(float);
    NativeDrivingEngine engine{physical,wheelWords,suspension.loadedWheels};
    NativeDrivingSteering steering{body,wheelWords};
    ProgressiveWheelBody wheelBody{body,*this};
    Chassis chassis{};
    SplineWheelForceState scriptedForces{};
    SuspensionSpline scriptedSuspension{&scriptedForces,{.value=.125f},{},{},{}};
    ChassisStateScalar scriptedSettled{},scriptedScale{};
    unsigned char scriptedFront=0,scriptedRear=0;
    float scriptedAero=0;
    RacerDriveTorque drive{};
    ChassisJumpStabilizer jump{&chassis,this,{},{}};
    ChassisStateScalar airTime{};
    float heightInput=0,countdown=0;
    unsigned resetFirst=0,resetSecond=0;
    std::array<SuspensionStepWheel*,4> stepWheels{};
    std::array<SuspensionStepWheel*,4> scriptedStepWheels{};
    std::array<WheelContactEnvironment,4> contacts{};
    std::array<math::TyreForceTables,4> tyreTables{};
    std::array<math::RacerTyreContext,4> racerTyres{};
    std::array<math::SimpleTyreContext,4> simpleTyres{};
    std::array<float,4> spinAngles{};
    std::array<unsigned,4> tyreDamage{};
    std::array<float,4> tyreBlowoutTime{};
    DrivingState published{};
    DrivingParameters parameters{};
    std::array<float,3> halfExtents{};
    std::array<const void*,4> retainedSurfaces{};
    struct TransmissionPort { const drive_torque::TransmissionTable* table; Impl* owner; } torquePort{};
    DrivingControls control{};
    const world::WorldQueryScene* scene=nullptr;
    bool ready=false,traffic=false;
    const void* cameraShakeSurface=nullptr;
    unsigned cameraShakeSurfaceKey=0x90a4d09au;
    std::unordered_map<unsigned,std::array<float,2>> cameraShakeSurfaceValues;
    bool staging=false;
    NativeVehiclePenetration penetration;
    bool drivingStepPrepared=false;
    float collisionMass=0;
    unsigned collectionKey=0;
    std::string resourceModel;
    std::vector<unsigned> upgradeLevels;
    std::vector<float> upgradeShares;
    bool manualSetting=false,stabilitySetting=true,humanDriver=true;
    DrivingMatrix scriptedPose{};
    bool scriptedPlaced=false;
    bool scriptedDynamics=false;
    bool simplePhysicsActive=false;
    std::vector<VehicleCollisionPrimitive> collisionPrimitives;
    world::WWorldPos worldPosition{};
    world::NativeTrackCollision::Query collisionQuery;
    std::vector<GroundCollisionMesh> meshes;
    std::vector<WorldCollisionEvent> impacts;
    // PVehicle6880E0 / cached188; the ordinary680840 height-query branch.
    bool damageOffWorld=false;
    bool visualDamageEnabled=true; // Missing profile holder admits68CD40.
    std::array<std::uintptr_t,43> motionMethods{};
    std::array<std::uintptr_t,21> bodyMethods{};
    std::array<std::uintptr_t,14> frameMethods{};
    struct Services final : WorldCollisionServices {
        Impl& self;
        BoundCollisionSurface shared{};
        explicit Services(Impl& owner):self(owner){}
        const float* Coefficient(RigidBody&,unsigned offset,unsigned index) override {
            const auto* base=self.Record(Ref::RigidBody).data()+offset;
            unsigned short count; std::memcpy(&count,base+2,2);
            return reinterpret_cast<const float*>(base+8+4*(index<count?index:0));
        }
        BoundCollisionSurface BindSurface(const void* p) override {
            const auto* b=static_cast<const unsigned char*>(p);
            return {p,Float(b+0xe0),Float(b+0xe8),nullptr};
        }
        BoundCollisionSurface& SharedSurface() override { return shared; }
        void ReleaseSurface(BoundCollisionSurface&) override {}
        void PlaceContact(RigidBody&,BoundCollisionSurface&,WorldContact& contact,CollisionFrame& out) override {
            out.SetInertiaDiagonal(self.Record(Ref::RigidBody).data()+0x20);
            ModifyVehicleWorldContact(self.humanDriver,contact.normal.values,
                self.physical.basis+8,self.physical.linearVelocity,out);
        }
        std::uintptr_t Identity(RigidBody& body) override { return reinterpret_cast<std::uintptr_t>(&body); }
        void ReportOffset(RigidBody& b,float* p) override { b.Motion().TransformWorldPoint(p,0); }
        void Publish(const WorldCollisionEvent& event) override {
            self.impacts.push_back(event);
            if(self.engine.DragsterEnabled())
                ApplyDragsterDamageCollision(self.copDamage.state,
                    reinterpret_cast<std::uintptr_t>(&self.body),event,
                    [&]{return self.body.Motion().Speed();},self.damageOffWorld,
                    self.traffic||self.copDamage.enabled||self.visualDamageEnabled);
            if(self.suspensionKind==DrivingSuspension::Simple) {
                const SimpleSuspensionCollisionContext source{self.physical.position,
                    self.physical.basis+8,self.physical.basis,self.body.extents};
                self.simpleSuspension.OnCollision(event,source);
            }
        }
    } services{*this};
    struct Input { unsigned mode=0; float steering=0; unsigned unused[3]{}; float throttle=0,brake=0,handbrake=0; } input;
    NativeVehicleLightState lights;
    template<class Table> struct Port { const Table* table; Impl* owner; };
    static Impl& Owner(void* p) { return *static_cast<Port<ChassisNativeOwnerTable>*>(p)->owner; }
    static RigidBody& FrameBody(void* p) { return *reinterpret_cast<RigidBody*>(static_cast<unsigned char*>(p)-offsetof(RigidBody,articulationSecondaryTable)); }
    Port<ChassisNativeOwnerTable> ownerPort{&ownerTable,this};
    Port<ChassisNativeBodyTable> bodyPort{&bodyTable,this};
    Port<ChassisNativeActuatorTable> actuatorPort{&actuatorTable,this};
    Port<ChassisNativeControlsTable> controlsPort{&controlsTable,this};
    Port<ChassisNativeVehicleTable> vehiclePort{&vehicleTable,this};
    inline static const ChassisNativeOptionalCodeTable gearTable{
        [](void* p) -> unsigned short {
            return static_cast<Port<ChassisNativeOptionalCodeTable>*>(p)->owner->engine.Gear();
        }
    };
    Port<ChassisNativeOptionalCodeTable> gearPort{&gearTable,this};
    Port<ChassisNativeWheelTable> wheelPort{&wheelTable,this};
    inline static const ChassisNativeContactTable contactTable{
        [](void* p,unsigned i) {return int(Owner(p).tyreDamage[i]);}
    };
    Port<ChassisNativeContactTable> contactPort{&contactTable,this};
    std::array<unsigned,3> driveVector{};
    std::array<unsigned,3> zeroVector{};
    ChassisAerodynamicGlobals aero{.5f,.4f,2.f,-.1f}; // Original 8F89D0..DC.
    // ReloadBehaviors selects a different PInput403F90 owner for Spline.
    // Its pedal publications must not replace the ordinary driver's record.
    Input scriptedInput{};
    DrivingControls scriptedControl{};
    wheel_forces::Wheel& Wheel(unsigned i) { return *reinterpret_cast<wheel_forces::Wheel*>(wheelWords[i].data()); }
    const std::vector<std::uint8_t>& Record(Ref ref) const { return attributes.Record(ref).bytes; }
    const void* Base(Ref ref) const { return Record(ref).data(); }
    static const ChassisNativeOwnerTable ownerTable;
    static const ChassisNativeBodyTable bodyTable;
    static const ChassisNativeActuatorTable actuatorTable;
    static const ChassisNativeControlsTable controlsTable;
    static const ChassisNativeVehicleTable vehicleTable;
    static const ChassisNativeWheelTable wheelTable;
    bool Initialize(const std::filesystem::path&,unsigned,const DrivingPose&,std::string&,std::string_view,std::span<const unsigned>,bool,DrivingSuspension,std::span<const float>);
    bool Advance(float dt,const DrivingControls&,const DrivingWorld&,bool scripted=false,
                 DrivingControlTask* driver=nullptr,std::string* error=nullptr,bool dragLaunchLocked=false);
    void LeaveSimplePhysics();
    void BindDrivingWorld(const DrivingWorld&);
    void IntegrateDrivingBody(float,RigidBodyWorldCollisionContext&);
    bool BeginDrivingStep(float,const DrivingWorld&);
    void PublishBodyMotion();
    void Brake(float value) override { scriptedInput.brake=scriptedControl.brake=value; }
    void First(float value) override { scriptedInput.throttle=scriptedControl.throttle=value; }
    void Second(float value) override { scriptedInput.handbrake=scriptedControl.handbrake=value; }
    void Publish();
    bool Collide(Impl&);
    // Existing providers retain all tyre and suspension arithmetic.
    unsigned WheelCount() override { return 4; }
    WheelContactEnvironment& Contact(unsigned i) override { return contacts[i]; }
    const math::TyreForceTables& Tyre(unsigned i) override { return tyreTables[i]; }
    float MinimumUpness() override { return .2f; } // 671730's original upness threshold.
    const math::SimpleTyreContext& SimpleTyre(unsigned i) override { return simpleTyres[i]; }
    const math::RacerTyreContext& RacerTyre(unsigned i) override { return racerTyres[i]; }
    math::Calculation TractionScale() override { return steering.Context().yawTractionControl.value; }
    unsigned ExtraRideHeight() override { return 0; }
    const volatile float& ResponseRate() override { return *racerTyres[0].responseRate; }
    void BindSurface(SuspensionWheel& wheel,const void* surface) override {
        unsigned index=4;
        for(unsigned i=0;i<4;++i)
            if(static_cast<void*>(&wheel)==static_cast<void*>(wheelWords[i].data()) ||
               static_cast<void*>(&wheel)==static_cast<void*>(scriptedWheelWords[i].data())){index=i;break;}
        if(index>=4 || !surface) return;
        // 66A4B0 retains a surface while its timer is positive.
        auto& timer=*reinterpret_cast<float*>(&wheelWords[index][0xb0/4]);
        if(timer<=0 || retainedSurfaces[index]==surface) {
            retainedSurfaces[index]=surface;
            racerTyres[index].owner=surface;
            simpleTyres[index].owner=surface;
            timer=Float(static_cast<const unsigned char*>(surface)+0xf4);
        }
    }
    // 6B2870's owner +B0 is PVehicle::GetSlipAngle688240, despite
    // the historical SimpleStepOwner helper's generic Height name.
    bool Enabled() override { return true; }
    // IRigidBody +28 (6711A0) returns angular velocity, not dimensions.
    const float* Size() override { return physical.angularRate; }
    math::Calculation Height() override { return vehicleSpeed.slipAngle; }
    math::Calculation Grade() override { return 0; }
    const float* Forward() override { return physical.linearVelocity; }
    void PublishVelocity(float* value) override { body.Motion().TransformWorldPoint(value,0); }
    math::Calculation Speed() override { return body.Motion().Speed(); }
    const float* PartForward() override { return physical.basis+8; }
    std::array<float,7> tunings{};
    bool hasTunings=false;
    const float* Tuning() override { return hasTunings?tunings.data():nullptr; }
    bool Airborne() override { return suspension.loadedWheels==0; }
    math::Calculation Lift() override { return 0; }
    const float* Axis() override { return body.worldDimensions; }
    bool Blocked() override { return physical.unknown_5c!=0; }
    struct CopDamage {
        DamageParameters parameters{};
        MechanicalVehicleDamage state{};
        std::array<float,3> observer{};
        bool enabled=false,observed=false;
    } copDamage;
    render::VehicleFlareHistory flareHistory;
};
const ChassisNativeOwnerTable NativeDrivingVehicle::Impl::ownerTable{
    [](void* p)->void* { return &Owner(p).bodyPort; }
};
const ChassisNativeBodyTable NativeDrivingVehicle::Impl::bodyTable{
    [](void* p)->math::Calculation { return Owner(p).physical.mass; },
    [](void* p) { return Words(Owner(p).physical.position); },
    [](void* p) { return Words(Owner(p).physical.linearVelocity); },
    [](void* p) { return Words(Owner(p).physical.angularRate); },
    [](void* p,void* out) { std::memcpy(out,Owner(p).physical.basis,48); },
    [](void* p,void* out)->const unsigned* { std::memcpy(out,Owner(p).body.extents,12); return static_cast<unsigned*>(out); },
    [](void* p) { return Owner(p).scene; },
    [](void* p,void* v,int translate) { Owner(p).body.Motion().TransformWorldPoint(static_cast<float*>(v),translate); },
    [](void* p,const float* f,const float* t) { Owner(p).body.Dynamics().AddForceAndTorque(f,t); },
    [](void* p,const float* f) { std::memcpy(Owner(p).physical.linearVelocity,f,12); },
    [](void* p,const float* t) { std::memcpy(Owner(p).physical.angularRate,t,12); },
    [](void* p,const float* f,const float* at) { Owner(p).body.Dynamics().AddForceAt(f,at); },
    [](void* p)->math::Calculation { return Owner(p).body.Motion().Speed(); }
};
const ChassisNativeActuatorTable NativeDrivingVehicle::Impl::actuatorTable{
    [](void* p)->const unsigned* { return Words(Owner(p).body.pivotOffset); },
    [](void* p)->const unsigned* { return Owner(p).physical.referenceVector; },
    [](void* p,float amount) {
        // Original 699FB0 scales motion and accumulators together.
        auto& state=Owner(p).physical;
        math::WithPrecision([&]<class Real>() {
            const Real scale=Real(1)-amount;
            for(unsigned i=0;i<3;++i) {
                state.linearVelocity[i]=Real(state.linearVelocity[i])*scale;
                state.angularRate[i]=Real(state.angularRate[i])*scale;
                state.accumulatedForce[i]=Real(state.accumulatedForce[i])*scale;
                state.accumulatedMoment[i]=Real(state.accumulatedMoment[i])*scale;
            }
        });
    },
    [](void* p) { return (Owner(p).physical.collisionFlags&0x0c)!=0; },
    [](void* p) { return Words(Owner(p).physical.accumulatedForce); },
    [](void* p) { return Words(Owner(p).physical.accumulatedMoment); },
    [](void* p,const float* center) { std::memcpy(Owner(p).body.pivotOffset,center,12); }
};
const ChassisNativeControlsTable NativeDrivingVehicle::Impl::controlsTable{
    [](void* p)->void* { auto& self=Owner(p);return self.scriptedDynamics?&self.scriptedInput:&self.input; }
};
const ChassisNativeVehicleTable NativeDrivingVehicle::Impl::vehicleTable{
    // Chassis::GatherControlState reads the same staging query688110.
    [](void* p) { return Owner(p).staging; }, [](void*)->unsigned short { return 0; },
    [](void*)->unsigned short { return 0; }, [](void*) { return false; },
    [](void*)->math::Calculation { return 1; }
};
const ChassisNativeWheelTable NativeDrivingVehicle::Impl::wheelTable{
    [](void*) { return 4u; },
    [](void* p) { const auto& self=Owner(p);return int(self.suspensionKind==DrivingSuspension::Simple?
    self.simpleSuspension.loadedWheels:self.suspension.loadedWheels); },
    [](void* p,unsigned i,int) { Owner(p).wheelWords[i][0xd0/4]=0; },
    // ISuspension+38: Racer6A9530 / Simple6AC260, the actual wheel skid.
    [](void* p,int i)->math::Calculation { const auto& self=Owner(p);
        return std::bit_cast<float>(self.wheelWords[i][(self.suspensionKind==DrivingSuspension::Simple?0xec:0x130)/4]); },
    // ISuspension+58: 6A96D0 / 6AC3E0 publishes front steering in turns.
    [](void* p,int i)->math::Calculation {
        if(unsigned(i)>=2)return 0;
        auto& self=Owner(p);
        const unsigned bits=self.suspensionKind==DrivingSuspension::Simple?
            (i==0?self.simpleSuspension.steeringOuterWord:self.simpleSuspension.steeringInnerWord):
            (i==0?self.steering.Context().steeringFirstResult:self.steering.Context().steeringSecondWord);
        return math::WithPrecision([&]<class Real>() -> math::Calculation {
            return math::RoundCalculation<Real>(math::Calculation(std::bit_cast<float>(bits))*std::bit_cast<float>(0x3e22f983u));
        });
    },
    [](void* p,unsigned i)->math::Calculation { return Owner(p).Wheel(i).compression.value; }
};

void NativeDrivingVehicle::Impl::ConfigureWheelVariant(unsigned i,DrivingSuspension kind) {
    auto& wheel=Wheel(i);
    const unsigned axle=i/2;
    if(kind==DrivingSuspension::Simple) {
        // SuspensionSimple_Tire68FF00: numeric reset and
        // constructor publications, without embedding serialized handles.
        wheelWords[i][0xe4/4]=0x3f800000u;
        wheelWords[i][0x118/4]=0x3f000000u;
        wheelWords[i][0x11c/4]=0x3f800000u;
        wheelWords[i][0xf0/4]=i;
        wheelWords[i][0x104/4]=axle;
        simpleSuspension.wheels[i]=&wheel;
        simpleDrive.wheels[i]=reinterpret_cast<SimpleDriveWheel*>(wheelWords[i].data());
        simpleTyres[i]={Base(Ref::Brakes),Base(Ref::Tires),nullptr,
            reinterpret_cast<const volatile int*>(wheelWords[i].data()+0x104/4)};
    } else {
        for(unsigned offset:{0xe8u,0xecu,0x110u,0x11cu,0x120u,0x128u,0x12cu})
            wheelWords[i][offset/4]=0x3f800000u;
        wheelWords[i][0x124/4]=0x3f000000u;
        wheelWords[i][0x138/4]=1;
        wheelWords[i][0x10c/4]=i/2;
        wheelWords[i][0xf8/4]=i;
    }
}
bool NativeDrivingVehicle::Impl::Initialize(const std::filesystem::path& root,unsigned key,
    const DrivingPose& spawn,std::string& error,std::string_view modelName,std::span<const unsigned> upgrades,bool trafficMode,DrivingSuspension selectedSuspension,std::span<const float> shares) {
    traffic=trafficMode;
    suspensionKind=selectedSuspension;
    if(!attributes.Load(root,key,error)) return false;
    if(!upgrades.empty() && !attributes.ApplyUpgradeLevels(upgrades,error,shares)) return false;
    collectionKey=key;resourceModel=modelName;upgradeLevels.assign(upgrades.begin(),upgrades.end());
    upgradeShares.assign(shares.begin(),shares.end());
    if(modelName.empty()) { error="native driving requires the selected car resource name"; return false; }
    // VehicleRenderConn's CollectionHandle at14 publishes ecar base at1C.
    // VehicleWheelFrame746750 indexes its width array D4/DC by render corner.
    std::string renderName(modelName);
    for(char& c:renderName)if(c>='A'&&c<='Z')c+='a'-'A';
    const auto& image=attributes.Image();
    const auto* render=image.Find(0xa5b543b7u,HashString(renderName.c_str()));
    skidWidths.fill(0);
    if(render && image.Range(render->base,0xdc))for(unsigned wheel=0;wheel<4;++wheel)
        if(wheel<(image.Word(render->base+0xd4)>>16) && image.Range(render->base+0xdc+wheel*4,4))
            skidWidths[wheel]=std::bit_cast<float>(image.Word(render->base+0xdc+wheel*4));
    collisionBounds=file::ShareImmutableResource<file::ResourceBundle>(root/"GLOBAL/GLOBALB.BUN",
        [&](auto& value,std::string& why){return value.Read(root/"GLOBAL/GLOBALB.BUN",why);},error);
    if(!collisionBounds)return false;
    // PrepareCreationDemand/6898xx uses the pvehicle base's collision key +18.
    std::span<const unsigned char> collisionRecords;
    if(!FindCollisionExtents(collisionBounds->Bytes(),0,Word(Record(Ref::Vehicle).data()+0x18),body.extents,published.modelPivot.data(),collisionRecords)) {
        error="missing native driving authored collision bounds";return false;
    }
    std::memcpy(halfExtents.data(),body.extents,12);
    body.state=&current;
    body.collisionPolicy=reinterpret_cast<BodyCollisionPolicy*>(const_cast<void*>(Base(Ref::RigidBody)));
    physical.mass=Float(Record(Ref::Vehicle).data()+0x38);
    math::WithPrecision([&]<class Real>() { physical.inverseMass=Real(1)/physical.mass; });
    std::memcpy(physical.position,spawn.transform.data()+12,12);
    std::memcpy(physical.linearVelocity,spawn.velocity.data(),12);
    std::memcpy(physical.basis,spawn.transform.data(),64);
    body.Motion().SetOrientation(spawn.transform.data());
    float inertia[3];
    math::ComputeBoxInertia(inertia,physical.mass,body.extents[0],body.extents[1],body.extents[2],
        static_cast<const float*>(Base(Ref::Vehicle)));
    std::memcpy(physical.referenceVector,inertia,12);
    reinterpret_cast<InertiaTensor*>(physical.referenceVector)->BuildWorldInverse(physical.basis,body.frameBasis);
    std::memcpy(body.pivotOffset,Record(Ref::RigidBody).data()+0x90,12);
    body.geometryList.next=body.geometryList.previous=&body.geometryList;
    body.ownedList.next=body.ownedList.previous=&body.ownedList;
    body.kind=1;
    // RigidBody construction (6B59F0): initial collision plane normal.
    body.worldDimensions[0]=0;body.worldDimensions[1]=1;body.worldDimensions[2]=0;
    body.field_dc=0;
    chassis.field_34=&ownerPort; chassis.field_48=&vehiclePort;
    chassis.field_54=&actuatorPort; chassis.field_58=&controlsPort;
    chassis.field_60=&gearPort; // 6A0590 reads the selected transmission gear.
    chassis.nativeWheelList=&wheelPort;
    chassis.field_6c=&contactPort;
    chassis.field_78=const_cast<void*>(Base(Ref::Chassis));
    chassis.aerodynamicGlobals=&aero;
    for(unsigned i=0;i<4;++i) {
        auto& wheel=Wheel(i);
        // 69E290/PlaceTires: physical anchors come from chassis and tires,
        // independently of the visual ecar corner coordinates.
        const auto& chassisRow=Record(Ref::Chassis);
        const auto& tiresRow=Record(Ref::Tires);
        const unsigned axle=i/2;
        const float spread=Float(chassisRow.data()+0x20+4*axle)-Float(tiresRow.data()+0x40+4*axle)*.001f;
        wheel.anchor.value[0]=spread*(i%2?.5f:-.5f);
        wheel.anchor.value[1]=-body.extents[1];
        wheel.anchor.value[2]=Float(chassisRow.data()+0x64)-(axle?Float(chassisRow.data()+0x54):0.f);
        math::WithPrecision([&]<class Real>() {
            // Original 66BEE0 diameter, then CreateTires' half-radius store.
            const Real diameter=Real(Float(tiresRow.data()+0x28+4*axle))*.01f*
                Float(tiresRow.data()+0x40+4*axle)*.002f+
                Real(Float(tiresRow.data()+0x30+4*axle))*.0254f;
            wheel.placementInput.value=diameter*.5f;
        });
        ConfigureWheelVariant(i,suspensionKind);
        wheelWords[i][0x58/4]=1;
        simpleSuspension.wheels[i]=&wheel;
        simpleDrive.wheels[i]=reinterpret_cast<SimpleDriveWheel*>(wheelWords[i].data());
        simpleTyres[i]={Base(Ref::Brakes),Base(Ref::Tires),nullptr,
            reinterpret_cast<const volatile int*>(wheelWords[i].data()+0x104/4)};
        stepWheels[i]=reinterpret_cast<SuspensionStepWheel*>(wheelWords[i].data());
        suspension.wheels[i]=&wheel;
        scriptedForces.wheels[i]=reinterpret_cast<SuspensionWheel*>(scriptedWheelWords[i].data());
        scriptedStepWheels[i]=reinterpret_cast<SuspensionStepWheel*>(scriptedWheelWords[i].data());
        // Spline_Tire 690CC0 stores its radius at CC; Racer_Tire uses C4.
        // C4/C8/CC cannot be shared with the racer's radius/brake/handbrake.
        scriptedForces.wheels[i]->radius.bits=wheel.placementInput.bits;
        drive.wheels[i]=reinterpret_cast<drive_torque::Wheel*>(wheelWords[i].data());
        const auto* index=reinterpret_cast<const volatile int*>(wheelWords[i].data()+0x10c/4);
        racerTyres[i].driveRows=Base(Ref::Brakes); racerTyres[i].tyreRows=Base(Ref::Tires); racerTyres[i].index=index;
        contacts[i]={nullptr,this,nullptr};
    }
    if(!steering.Initialize(attributes,error)) return false;
    for(unsigned i=0;i<4;++i) steering.ConfigureTyre(racerTyres[i]);
    suspension.steering=&steering.Context();
    suspension.attributes=reinterpret_cast<wheel_forces::AxleResponseAttributes*>(const_cast<void*>(Base(Ref::Chassis)));
    // The landing torque coefficient is read at +4C of the tires record.
    suspension.landing=reinterpret_cast<wheel_forces::LandingAttributes*>(const_cast<void*>(Base(Ref::Tires)));
    suspension.runtime=&wheelBody;
    simpleSuspension.runtime=&wheelBody;
    simpleSuspension.attributes=suspension.attributes;
    simpleSuspension.landing=suspension.landing;
    simpleSuspension.axle=reinterpret_cast<const AckermanAxle*>(Base(Ref::Chassis));
    simpleSuspension.steeringGain=reinterpret_cast<const float*>(Record(Ref::Tires).data()+0x48);
    simpleSuspension.steeringDegrees=45.f;
    simpleDrive.attributes=reinterpret_cast<const SimpleDriveAttributes*>(Base(Ref::Transmission));
    static SimpleDriveInputTable simpleTorqueTable=[] {
        SimpleDriveInputTable result{};
        result.read=+[](SimpleDriveInput* p)->math::Calculation {
            auto* self=static_cast<SimpleTorquePort*>(p)->owner;
            return self->engine.DriveTorque();
        };
        return result;
    }();
    simpleTorqueInput.table=&simpleTorqueTable;
    simpleTorqueInput.owner=this;
    simpleDrive.input=&simpleTorqueInput;
    scriptedForces.runtime=&wheelBody;
    scriptedForces.attributes=reinterpret_cast<spline_forces::Attributes*>(const_cast<void*>(Base(Ref::Chassis)));
    scriptedForces.friction=reinterpret_cast<spline_forces::Friction*>(const_cast<void*>(Base(Ref::Tires)));
    drive.attributes=reinterpret_cast<drive_torque::Attributes*>(const_cast<void*>(Base(Ref::Transmission)));
    static const drive_torque::TransmissionTable torqueTable=[] {
        drive_torque::TransmissionTable t{};
        t.driveTorque=+[](void* p) { return float(static_cast<TransmissionPort*>(p)->owner->engine.DriveTorque()); };
        return t;
    }();
    // Transmission port storage belongs to the same owner, outside raw file rows.
    torquePort={&torqueTable,this}; drive.transmission=&torquePort;
    if(traffic && attributes.Record(Ref::Induction).bytes.empty()) {
        // EngineTraffic::RefreshShiftPoints opens induction/default even
        // when its pvehicle has no induction reference (6A2C90).
        const auto& image=attributes.Image();
        const auto owner=nfs::HashString("induction");
        const auto* source=image.Find(owner,0xeec2271au);
        const auto schema=std::find_if(image.classes.begin(),image.classes.end(),[&](const auto& c){return c.key==owner;});
        if(!source||schema==image.classes.end()){error="missing default traffic induction";return false;}
        const auto size=image.Word(schema->header+16)&65535;
        if(!size||!image.Range(source->base,size)){error="truncated default traffic induction";return false;}
        defaultTrafficInduction={owner,source->key,{image.bytes.begin()+source->base,image.bytes.begin()+source->base+size}};
    }
    const auto collection=[&](Ref ref) { const auto& row=traffic && ref==Ref::Induction && attributes.Record(ref).bytes.empty()
            ?defaultTrafficInduction:attributes.Record(ref);
        return PowertrainCollection{nullptr,const_cast<attrib::NativeDrivingRecord*>(&row),row.bytes.data(),0,0,0}; };
    engine.Initialize({collection(Ref::Vehicle),collection(Ref::Engine),collection(Ref::Transmission),
        collection(Ref::Tires),collection(Ref::Induction),collection(Ref::Nitrous)},key,traffic,suspensionKind==DrivingSuspension::Simple);
    const auto address=[](auto fn) { return reinterpret_cast<std::uintptr_t>(fn); };
    bodyMethods[0x40/4]=address(+[](void*)->bool {return false;});
    bodyMethods[0x4c/4]=address(+[](void* p)->bool {return static_cast<RigidBody*>(p)->CanCollideWithWorld();});
    bodyMethods[0x50/4]=address(+[](void* p)->bool {return static_cast<RigidBody*>(p)->CanCollideWithGround();});
    body.table=reinterpret_cast<std::uintptr_t>(bodyMethods.data());
    motionMethods[0xa4/4]=address(+[](void* p,float* v,int flag){static_cast<RigidBodyMotion*>(p)->TransformWorldPoint(v,flag);});
    motionMethods[0xa0/4]=address(+[](void* p,float* v,int flag){static_cast<RigidBodyMotion*>(p)->TransformLocalVector(v,flag);});
    motionMethods[0x94/4]=address(+[](void* p,const float* v){static_cast<RigidBodyDynamics*>(p)->AddTorque(v);});
    motionMethods[0x8c/4]=address(+[](void* p,const float* v){static_cast<RigidBodyDynamics*>(p)->AddLinearForce(v);});
    body.motionTable=reinterpret_cast<std::uintptr_t>(motionMethods.data());
    frameMethods[0]=address(+[](void* p)->const float*{return FrameBody(p).state[0]->position;});
    frameMethods[2]=address(+[](void* p)->const float*{return FrameBody(p).state[0]->angularRate;});
    frameMethods[4]=address(+[](void* p)->const float*{return FrameBody(p).state[0]->linearVelocity;});
    frameMethods[6]=address(+[](void* p)->const void*{return FrameBody(p).state[0]->basis;});
    frameMethods[10]=address(+[](void* p)->const float*{return reinterpret_cast<const float*>(FrameBody(p).state[0]->referenceVector);});
    frameMethods[11]=address(+[](void* p)->math::Calculation{return FrameBody(p).state[0]->mass;});
    frameMethods[12]=address(+[](void* p)->const float*{return FrameBody(p).pivotOffset;});
    frameMethods[13]=address(+[](void* p)->unsigned char{return FrameBody(p).IsImmobile();});
    body.articulationSecondaryTable=reinterpret_cast<std::uintptr_t>(frameMethods.data());
    physical.collisionFlags=0x40;
    physical.participationFlags=2;
    if(Float(Record(Ref::RigidBody).data()+0x10)!=0) physical.collisionFlags|=0x20;
    if(Float(Record(Ref::RigidBody).data()+0x60)!=0) physical.participationFlags|=8;
    const auto policy=Record(Ref::RigidBody);
    if(!DecodeVehicleCollisionGeometry(collisionRecords,reinterpret_cast<const float*>(policy.data()),
        Word(policy.data()+0xa8),collisionPrimitives,error))return false;
    if(collisionPrimitives.empty()) {
        const unsigned surface[2]{},quaternion[4]{0,0,0,0x3f800000u},context[1]{};
        const float offset[3]{};
        float dimensions[3];
        for(unsigned i=0;i<3;++i)dimensions[i]=body.extents[i]+Float(policy.data()+i*4);
        collisionPrimitives.emplace_back();
        collisionPrimitives.back().primitive.Initialize({dimensions,offset,surface,1,quaternion,7,context});
        collisionPrimitives.back().surfaceKey=Word(policy.data()+0xa8);
    }
    LinkVehicleCollisionGeometry(body,physical,collisionPrimitives);
    parameters.maxSpeed=engine.MaximumSpeed();
    parameters.minGrip=std::min(Float(Record(Ref::Tires).data()+0x38),Float(Record(Ref::Tires).data()+0x3c));
    math::WithPrecision([&]<class Real>() {
        const Real gravity=Float(Record(Ref::RigidBody).data()+0xf0);
        const Real load=ai::PotentialScaledPartLoad(Base(Ref::Chassis),parameters.maxSpeed);
        parameters.maxGrip=((-(load/physical.mass)+gravity)/gravity)*parameters.minGrip;
    });
    ready=true; Publish(); return true;
}

void NativeDrivingVehicle::Impl::LeaveSimplePhysics() {
    if(simplePhysicsActive){
        // DisableSimplePhysics415E80 transfers the final simple pose and
        // speed to the detailed owner. Both modes here borrow the same body,
        // so retain its position, orientation and velocity without relocating.
        // Forces from the last detailed step must not survive the suspension.
        std::fill_n(physical.accumulatedForce,3,0.f);
        std::fill_n(physical.accumulatedMoment,3,0.f);
        reinterpret_cast<InertiaTensor*>(physical.referenceVector)->BuildWorldInverse(physical.basis,body.frameBasis);
        vehicleSpeed.Update(this);
        MatchSuspensionSpeed(vehicleSpeed.signedSpeed);
        engine.MatchRoadSpeed(vehicleSpeed.signedSpeed);
        physical.modelingState=0;
        simplePhysicsActive=false;
    }
}
void NativeDrivingVehicle::Impl::BindDrivingWorld(const DrivingWorld& world) {
    scene=world.scene;
    body.worldCollider=&world.collision->Collider(collisionQuery,body.colliderWord);
    services.shared=services.BindSurface(scene->defaultSurface);
    for(auto& shape:collisionPrimitives)
        shape.primitive.surfaceCollection=reinterpret_cast<std::uintptr_t>(world.collision->SurfaceCollection(shape.surfaceKey));
    for(unsigned i=0;i<4;++i) {
        contacts[i].scene=scene;
        if(!retainedSurfaces[i]) BindSurface(*reinterpret_cast<SuspensionWheel*>(wheelWords[i].data()),scene->defaultSurface);
    }
}
void NativeDrivingVehicle::Impl::IntegrateDrivingBody(float dt,RigidBodyWorldCollisionContext& collision) {
    float previousPosition[3];std::memcpy(previousPosition,physical.position,sizeof previousPosition);
    RigidBodyFrameCycle frame(body);
    frame.BeginFrame(std::bit_cast<unsigned>(dt));
    if(staging)RestrictStagedBodyMotion(body,previousPosition);
    frame.EndFrame(collision,dt);
}
bool NativeDrivingVehicle::Impl::BeginDrivingStep(float dt,const DrivingWorld& world) {
    if(!ready||drivingStepPrepared||!world.scene||!world.scene->defaultSurface||!world.collision||
       !(dt>0)||!std::isfinite(dt))return false;
    LeaveSimplePhysics();BindDrivingWorld(world);
    impacts.clear();physical.modelingState=0;
    RigidBodyWorldCollisionContext collision{world.collision->Collider(collisionQuery,body.colliderWord),world.collision->Refresh(collisionQuery),
        *scene,worldPosition,world.collision->WorldBoxes(),meshes,services};
    RigidBody::BeginSimulationStep();
    IntegrateDrivingBody(dt,collision);
    RigidBody::EndSimulationStep();
    if(engine.DragsterEnabled())damageOffWorld=!world.HasDetailedGround(physical.position);
    drivingStepPrepared=true;PublishBodyMotion();return true;
}

bool NativeDrivingVehicle::Impl::Advance(float dt,const DrivingControls& requested,const DrivingWorld& world,bool scripted,
                                        DrivingControlTask* driver,std::string* error,bool dragLaunchLocked) {
    if(!ready || !world.scene || !world.scene->defaultSurface || !world.collision || !(dt>0) || !std::isfinite(dt)) return true;
    penetration.Advance(dt,sim::SimulationClock::ElapsedSeconds());
    const bool prepared=drivingStepPrepared;drivingStepPrepared=false;
    LeaveSimplePhysics();
    if(!prepared)BindDrivingWorld(world);
    auto publishControls=[&](const DrivingControls& value) {
        auto& currentControl=scripted?scriptedControl:control;
        auto& currentInput=scripted?scriptedInput:input;
        currentControl=value;
        currentInput.steering=value.steering;
        currentInput.throttle=value.throttle;
        currentInput.brake=value.brake;
        currentInput.handbrake=value.handbrake;
    };
    DrivingControls controls=requested;
    publishControls(controls);
    // DamageRacer69C7D0 delivers the blown state after Puncture69C730's
    // half-second countdown. Chassis::GatherContactState consumes state 2.
    for(unsigned i=0;i<4;++i)if(tyreDamage[i]==1) {
        tyreBlowoutTime[i]=float(math::Calculation(tyreBlowoutTime[i])-dt);
        if(tyreBlowoutTime[i]<=0){tyreBlowoutTime[i]=0;tyreDamage[i]=2;}
    }
    if(!prepared){impacts.clear();physical.modelingState=0;}
    RigidBody::BeginSimulationStep();
    std::optional<RigidBodyWorldCollisionContext> collision;
    if(!prepared)collision.emplace(RigidBodyWorldCollisionContext{world.collision->Collider(collisionQuery,body.colliderWord),world.collision->Refresh(collisionQuery),
        *scene,worldPosition,world.collision->WorldBoxes(),meshes,services});
    const bool simpleDynamics=!scripted && suspensionKind==DrivingSuspension::Simple;
    if(simpleDynamics&&!prepared) {
        // SimSystem dynamics integrate the preceding accumulators.
        IntegrateDrivingBody(dt,*collision);
    }
    if(driver) {
        // ExecuteDynamics has advanced the body. Human42F140 and OnDriving408690
        // now publish inputs consumed by this tick's suspension solver.
        PublishBodyMotion();
        if(!driver->Drive(dt,controls,*error)) { RigidBody::EndSimulationStep();return false; }
        publishControls(controls);
    }
    ChassisStateScalar elapsed{}; elapsed.value=dt;
    if(scripted) {
        if(!scriptedDynamics)for(unsigned i=0;i<4;++i){
            std::memcpy(scriptedWheelWords[i].data(),wheelWords[i].data(),0xc4);
            scriptedForces.wheels[i]->angularVelocity.bits=wheelWords[i][0xd0/4];
        }
        scriptedDynamics=true;
        // 691110 calls SuspensionSpline's step before applying the authored
        // X/Z and yaw. Its force pass retains vertical/pitch/roll dynamics.
        SplineSuspensionStepContext step{&chassis,&scriptedSuspension,this,&body,&input,
            reinterpret_cast<const float*>(Record(Ref::Transmission).data()+0x70),
            &scriptedAero,scriptedStepWheels.data(),scriptedSettled,scriptedScale,scriptedFront,scriptedRear};
        step.SimulateStep(elapsed);
        for(unsigned i=0;i<4;++i){
            // The common contact prefix and wheel spin survive behavior
            // switching; each tire keeps its own variant's control layout.
            std::memcpy(wheelWords[i].data(),scriptedWheelWords[i].data(),0xc4);
            wheelWords[i][0xd0/4]=scriptedForces.wheels[i]->angularVelocity.bits;
        }
        suspension.loadedWheels=scriptedForces.loadedWheels;
        engine.Step(dt,scriptedControl,dragLaunchLocked);
    } else if(suspensionKind==DrivingSuspension::Simple) {
        scriptedDynamics=false;
        engine.Step(dt,controls,dragLaunchLocked);
        // 6B2870 uses its own live 114/118/120/124 state and Simple tyres.
        SimpleSuspensionStepContext step{&chassis,this,this,&body,&body,nullptr,
            &simpleDrive,&simpleSuspension,&jump,stepWheels.data(),
            simpleSuspension.loadedWheels,simpleSuspension.collisionResponseBits,simpleAirborne,simpleRest};
        step.SimulateStep(elapsed);
        suspension.loadedWheels=simpleSuspension.loadedWheels;
    } else {
        scriptedDynamics=false;
        engine.Step(dt,controls,dragLaunchLocked);
        steering.SetControls(controls);
        auto& steerState=steering.Context();
        // 68F0D0 reads the burnout pulse left by the previous wheel solve.
        drive.burnout=steerState.burnout.cycles;
        drive.burnoutTraction.value=steerState.burnout.amplitude;
        RacerSuspensionStepContext step{&chassis,this,this,&body.Dynamics(),&drive,&suspension,
            &jump,stepWheels.data(),steerState.driftCharge,steerState.driftFraction.value,
            steerState.collisionTimer,steerState.wallSteerLeft.bits,steerState.wallSteerRight.bits};
        step.SimulateStep(elapsed);
    }
    if(!simpleDynamics&&!prepared) {
        // Callers without an explicit dynamics phase retain their ordering.
        IntegrateDrivingBody(dt,*collision);
    }
    // RefreshSimulationInterfaces680840 publishes the next cached off-world
    // reply after dynamics. Contact delivery above consumes the prior reply.
    if(!prepared&&engine.DragsterEnabled())damageOffWorld=!world.HasDetailedGround(physical.position);
    lights.Step(dt,scripted?scriptedInput.brake:input.brake,humanDriver,engine.Gear()==0);
    RigidBody::EndSimulationStep();
    for(unsigned i=0;i<4;++i) spinAngles[i]+=Float(wheelWords[i].data()+0xd0/4)*dt;
    Publish();
    return true;
}
void NativeDrivingVehicle::Impl::PublishBodyMotion() {
    std::memcpy(published.body.data(),physical.basis,64);
    std::memcpy(published.body.data()+12,physical.position,12);
    std::memcpy(published.velocity.data(),physical.linearVelocity,12);
    std::memcpy(published.angularVelocity.data(),physical.angularRate,12);
    published.speed=body.Motion().Speed();
}

// Publish the complete vehicle once the suspension and transmission have stepped.
void NativeDrivingVehicle::Impl::Publish() {
    if(suspensionKind==DrivingSuspension::Simple)vehicleSpeed.Update(this);
    published.lightFlags=lights.flags;
    PublishBodyMotion();
    // 686060 and 692640 publish wheel-driven road speed to the HUD.
    published.speedometer=engine.ReadSpeedometer(published.speedometer);
    published.nitrousCharge=engine.NitrousCharge();
    published.nitrousActive=engine.VisualNitrousActive();
    published.heading=std::atan2(physical.basis[8],physical.basis[10]);
    published.rpm=engine.AngularVelocity()*(60.f/6.2831853071795864769f);
    published.gear=engine.Gear();
    published.loadedWheels=suspension.loadedWheels;
    published.airborne=suspension.loadedWheels==0;
    for(unsigned i=0;i<4;++i){
        // Racer6A9610 and TireOnGround6A9650 use the same physical78 word.
        // SoundCar enumerates this source before the visual rear-wheel swap.
        published.soundCompression[i]=Wheel(i).compression.value;
        published.soundGrounded[i]=Wheel(i).compression.value>0;
    }
    // ISuspension +6C: current lock degrees to turns (6A9700/6AC410).
    parameters.steeringPeriod=(suspensionKind==DrivingSuspension::Simple?simpleSuspension.steeringDegrees:
        steering.Context().steeringRange.value)*(1.f/360.f);
    for(unsigned i=0;i<4;++i) {
        const unsigned physicalIndex=i<2?i:5-i; // API FL FR RR RL; native FL FR RL RR.
        const auto& wheel=Wheel(physicalIndex);
        for(unsigned axis=0;axis<3;++axis) published.wheelAnchors[i][axis]=wheel.anchor.value[axis];
        float center[3];
        float local[3]{wheel.anchor.value[0],wheel.anchor.value[1],wheel.anchor.value[2]};
        reinterpret_cast<const math::Matrix4*>(published.body.data())->TransformPoint(local,center);
        const float ride=Float(Record(Ref::Chassis).data()+0x18+(physicalIndex/2)*4)*.0254f;
        const float deflection=wheel.compression.value+wheel.placementInput.value-ride;
        for(unsigned j=0;j<3;++j) center[j]+=physical.basis[4+j]*deflection;
        DrivingMatrix steer{}; Identity(steer.data());
        const float angle=suspensionKind==DrivingSuspension::Simple?
            (physicalIndex==0?std::bit_cast<float>(simpleSuspension.steeringOuterWord):
             physicalIndex==1?std::bit_cast<float>(simpleSuspension.steeringInnerWord):0.f):
            physicalIndex==0?std::bit_cast<float>(steering.Context().steeringFirstResult):
            physicalIndex==1?std::bit_cast<float>(steering.Context().steeringSecondWord):0.f;
        const float c=std::cos(angle),s=std::sin(angle);
        steer[0]=c;steer[2]=-s;steer[8]=s;steer[10]=c;
        math::MultiplyMatricesBuffered(steer.data(),published.body.data(),published.brakes[i].data());
        std::copy(center,center+3,published.brakes[i].data()+12);
        DrivingMatrix spin{};Identity(spin.data());
        const float sc=std::cos(spinAngles[physicalIndex]),ss=std::sin(spinAngles[physicalIndex]);
        spin[5]=sc;spin[6]=ss;spin[9]=-ss;spin[10]=sc;
        math::MultiplyMatricesBuffered(spin.data(),published.brakes[i].data(),published.wheels[i].data());
    }
}
NativeDrivingVehicle::NativeDrivingVehicle():impl_(std::make_unique<Impl>()){}
bool DrivingWorld::HasDetailedGround(const float position[3]) const{
    const auto* queried=collision?&collision->DetailedScene():scene;
    if(!queried)return false;
    float height;
    return world::WorldHeightAtPoint(*queried,position,&height,nullptr);
}
NativeDrivingVehicle::~NativeDrivingVehicle()=default;
render::VehicleFlareHistory& NativeDrivingVehicle::FlareHistory() const {
    return impl_->flareHistory;
}
bool NativeDrivingVehicle::Initialize(const std::filesystem::path& root,std::uint32_t key,
    const DrivingPose& pose,std::string& error,std::string_view model,std::span<const unsigned> upgrades,bool traffic,DrivingSuspension suspension) {
    return Initialize(root,key,pose,error,model,upgrades,traffic,suspension,{});
}
bool NativeDrivingVehicle::Initialize(const std::filesystem::path& root,std::uint32_t key,
    const DrivingPose& pose,std::string& error,std::string_view model,std::span<const unsigned> upgrades,
    bool traffic,DrivingSuspension suspension,std::span<const float> shares) {
    auto replacement=std::make_unique<Impl>();
    if(!replacement->Initialize(root,key,pose,error,model,upgrades,traffic,suspension,shares)) return false;
    impl_=std::move(replacement);return true;
}
void NativeDrivingVehicle::Step(float dt,const DrivingControls& controls,const DrivingWorld& world) {impl_->Advance(dt,controls,world);}
bool NativeDrivingVehicle::BeginDrivingStep(float dt,const DrivingWorld& world) {return impl_->BeginDrivingStep(dt,world);}
void NativeDrivingVehicle::SetStaging(bool enabled) {
    if(impl_->staging==enabled)return;
    impl_->staging=enabled;impl_->engine.SetStaging(enabled);
    // SetFlag669050 sends SetSpeed(0) only on the rising transition.
    if(enabled)SetSpeed(0.f);
}
bool NativeDrivingVehicle::StepWithDriver(float dt,DrivingControls& controls,const DrivingWorld& world,
                                          DrivingControlTask& driver,std::string& error) {
    if(!impl_->Advance(dt,controls,world,false,&driver,&error))return false;
    controls=impl_->control;
    return true;
}
void NativeDrivingVehicle::StepSimplePhysics(float dt,unsigned targetSpeedWord,std::span<const unsigned,3> destination,
        ai::SimpleVehiclePhysicsQueries& queries,const DrivingWorld& world){
    auto& s=*impl_;
    if(!s.ready || !world.scene || !world.scene->defaultSurface || !world.collision ||
       !(dt>0) || !std::isfinite(dt) || queries.PhysicsMode()!=2)return;
    // Entering coarse motion consumes any detailed phase already run this tick.
    s.drivingStepPrepared=false;
    s.scene=world.scene;
    s.body.worldCollider=&world.collision->Collider(s.collisionQuery,s.body.colliderWord);
    s.impacts.clear();
    ai::SimpleVehiclePhysicsState input{targetSpeedWord,destination.data(),s.body,s.worldPosition,*world.scene,queries};
    ai::UpdateSimpleVehiclePhysics(input,dt);
    s.simplePhysicsActive=true;
    s.physical.modelingState=0;
    // The simple owner changes pose and velocities directly; no detailed
    // suspension or rigid-body integration is allowed to advance them again.
    for(unsigned i=0;i<4;++i){
        const float radius=Float(s.wheelWords[i].data()+0xc4/4);
        if(radius>0)s.spinAngles[i]+=s.body.Motion().Speed()/radius*dt;
    }
    s.Publish();
}
bool NativeDrivingVehicle::SimplePhysicsActive() const{return impl_->simplePhysicsActive;}
float NativeDrivingVehicle::SuspensionRideHeight(unsigned wheel) const{
    // ISuspension+64 / RideHeight68E530. This owner's ExtraRideHeight
    // provider is zero; the authored axle height still rounds to binary32.
    return math::WithPrecision([&]<class Real>(){
        return math::StoreCalculation32(math::RoundCalculation<Real>(
            math::Calculation(Float(impl_->Record(Ref::Chassis).data()+0x18+(wheel/2)*4))*.0254f));
    });
}
void NativeDrivingVehicle::StepScripted(float dt,const DrivingWorld& world) {
    if(!(dt>0)||!std::isfinite(dt))return;
    // ExecuteDynamics consumes the preceding forces. 691110 then publishes
    // this task's spline forces and authored pose for the following step.
    if(!impl_->drivingStepPrepared&&!impl_->BeginDrivingStep(dt,world))return;
    impl_->Advance(dt,{},world,true);
}
void NativeDrivingVehicle::StepUnanimated(float dt,const DrivingWorld& world) {
    // ExecuteDynamics precedes the reloaded ordinary behavior's task. Neither
    // SetAnimating nor ReloadBehaviors constructs a new body or pedal record.
    if(!impl_->BeginDrivingStep(dt,world))return;
    impl_->Advance(dt,impl_->control,world);
}
void NativeDrivingVehicle::SetPlayerSettings(bool manual,bool stability) {
    impl_->manualSetting=manual;impl_->stabilitySetting=stability;
    impl_->engine.SetManualTransmission(manual&&!impl_->playerAIControlled);
    impl_->steering.SetPlayerSettings(stability);
}
void NativeDrivingVehicle::SetHumanDriver(bool human) {
    impl_->humanDriver=human;
    impl_->steering.SetHumanDriver(human);
    // 685240: RBComplexParams collider flags for driverClass 0 (player)
    // and 1 (AI racer), copied to RigidBody+104 by construction 6B59F0.
    impl_->body.colliderWord=human?0u:0x40u;
}
void NativeDrivingVehicle::Impl::MatchSuspensionSpeed(float metresPerSecond) {
    math::WithPrecision([&]<class Real>() {
        // ISuspension slot 0x70 has distinct implementations for Racer
        // (68E5D0) and Simple (690100). Their tire tails differ after D0.
        for(auto& wheel:wheelWords) {
            const float radius=std::bit_cast<float>(wheel[0xc4/4]);
            wheel[0xd0/4]=std::bit_cast<unsigned>(float(Real(metresPerSecond)/radius));
            wheel[0xc8/4]=0;
            wheel[0xcc/4]=0;
            if(suspensionKind==DrivingSuspension::Simple) {
                wheel[0xf4/4]=std::bit_cast<unsigned>(metresPerSecond);
                wheel[0x108/4]=0x3f800000u;
                reinterpret_cast<unsigned char*>(wheel.data())[0x10c]=0;
                wheel[0xe8/4]=0;
                wheel[0x114/4]=0;
                wheel[0x110/4]=0;
            } else {
                wheel[0xfc/4]=std::bit_cast<unsigned>(metresPerSecond);
                wheel[0x110/4]=0x3f800000u;
                reinterpret_cast<unsigned char*>(wheel.data())[0x134]=0;
                wheel[0xf0/4]=0;
                wheel[0x108/4]=0;
                wheel[0xf4/4]=0;
                wheel[0x130/4]=0;
            }
        }
    });
    if(suspensionKind==DrivingSuspension::Racer) {
        auto& control=steering.Context();
        control.burnout={0,0,1,0};
        control.driftCharge.bits=0;
        control.driftFraction.bits=0;
    }
}
void NativeDrivingVehicle::Impl::ResetSimpleContacts() {
    // PhysicsObject::ResetBehavior684A80 dispatches to6902F0 after
    // ground placement. Seed actual contacts and their static compression
    // before any solver computes a damper velocity from the old value.
    float matrix[16];std::memcpy(matrix,physical.basis,sizeof matrix);
    std::copy_n(physical.position,3,matrix+12);matrix[15]=1.f;
    const float zero[3]{};
    unsigned loaded=0;
    math::WithPrecision([&]<class Real>() {
        for(unsigned i=0;i<4;++i) {
            auto& words=wheelWords[i];
            // Wheel671460 and Simple_Tire68FE20 preserve the authored
            // radius, axle and anchor while resetting contact state.
            std::memset(words.data(),0,0x3c);
            words[0x34/4]=0x3ccccccdu; // WWorldPos449320 contact tolerance.
            for(unsigned offset:{0x3cu,0x40u,0x44u,0x48u,0x5cu,0x60u,0x64u,
                0x68u,0x78u,0x8cu,0x90u,0x94u,0xb0u,0xb4u,0xb8u,0xbcu,0xc0u,
                0xc8u,0xccu,0xd0u,0xd4u,0xd8u,0xdcu,0xe0u,0xe8u,0xecu,0xf4u,
                0x110u,0x114u})words[offset/4]=0;
            words[0xe4/4]=0x3f800000u;words[0x108/4]=0x3f800000u;
            reinterpret_cast<unsigned short*>(words.data())[0x10c/2]=0;
            words[0x118/4]=0x3f000000u;
            retainedSurfaces[i]=nullptr;
            auto& contact=contacts[i];contact.scene=scene;contact.surface=scene->defaultSurface;
            auto& wheel=*reinterpret_cast<SuspensionWheel*>(words.data());
            WheelPlacementArguments args{};
            args.spin=physical.angularRate;
            args.linearVelocity=physical.linearVelocity;
            args.matrixOrSink.pointer=matrix;
            args.centreOrSpeedSquared.pointer=zero;
            args.extra.bits=words[0xc4/4];args.bodyWorld=scene;
            args.travel.value=Real(halfExtents[1])+halfExtents[1];
            // InitPosition671730: body motion, radius as extra reach,
            // twice body half-height, then RideHeight+penetration.
            if(!wheel.PlaceContact(args,contact))continue;
            const Real ride=Real(Float(Record(Ref::Chassis).data()+0x18+(i/2)*4))*.0254f;
            const Real compression=ride+wheel.penetration.value;
            if(compression>wheel_forces::ForceEpsilon() && compression>0) {
                wheel.compression.value=compression;++loaded;
            } else wheel.compression.bits=0;
        }
    });
    simpleSuspension.loadedWheels=loaded;suspension.loadedWheels=loaded;
    simpleSuspension.collisionResponseBits=0;simpleAirborne.bits=0;simpleRest.bits=0;
}

void NativeDrivingVehicle::SetPlayerAIControl(bool enabled) {
    auto& s=*impl_;
    if(!s.ready || s.playerAIControlled==enabled)return;
    // Human4291C0 changes its control owner, while the car remains a player.
    // EEnableAIPhysics638040 exchanges behavior; it does not rebuild PVehicle.
    if(enabled)s.playerSuspension=s.suspensionKind;
    const auto kind=enabled?DrivingSuspension::Simple:s.playerSuspension;
    s.vehicleSpeed.Update(&s);
    const float speed=s.vehicleSpeed.signedSpeed;
    if(s.suspensionKind!=kind) {
        // Preserve the authored wheel anchors and radius across the behavior change.
        for(unsigned i=0;i<4;++i) {
            std::fill(s.wheelWords[i].begin()+0xc8/4,s.wheelWords[i].end(),0u);
            s.ConfigureWheelVariant(i,kind);
        }
        s.suspensionKind=kind;
        s.engine.SetSimpleWheels(kind==DrivingSuspension::Simple);
        s.simpleSuspension.loadedWheels=s.suspension.loadedWheels;
        s.simpleSuspension.collisionResponseBits=0;
        s.simpleAirborne.bits=0;
        s.simpleRest.bits=0;
        if(kind==DrivingSuspension::Simple && s.scene)s.ResetSimpleContacts();
    }
    // The ISuspension speed match precedes the transmission RPM/gear match.
    s.MatchSuspensionSpeed(speed);
    s.engine.MatchRoadSpeed(speed);
    s.playerAIControlled=enabled;
    s.engine.SetManualTransmission(enabled?false:s.manualSetting);
    s.steering.SetHumanDriver(!enabled);
    s.Publish();
}
bool NativeDrivingVehicle::PlayerAIControlled() const {return impl_->playerAIControlled;}
void NativeDrivingVehicle::SetSpeed(float metresPerSecond) {
    auto& s = *impl_;
    math::WithPrecision([&]<class Real>() {
        for (unsigned axis = 0; axis != 3; ++axis)
            s.physical.linearVelocity[axis] = float(Real(metresPerSecond) * s.physical.basis[8 + axis]);
        s.MatchSuspensionSpeed(metresPerSecond);
    });
    s.engine.MatchRoadSpeed(metresPerSecond);
    s.Publish();
}

void NativeDrivingVehicle::FetchPlayerControls(const input::native::DrivingFrame& frame,DrivingControls& controls,bool afterDynamics) {
    auto& engine=impl_->engine;
    const auto& body=State();
    const float forward=body.velocity[0]*body.body[8]+body.velocity[1]*body.body[9]+body.velocity[2]*body.body[10];
    const float speed=forward<0?-body.speed:body.speed;
    // FetchInput6A8870: ShiftBy, direction assist, then brake assist.
    engine.PreparePlayerShift(controls.shift,afterDynamics);
    controls.shift=0;
    const unsigned gear=engine.Gear();
    const unsigned requested=input::native::RequestedPlayerGear(frame,speed,gear);
    if(requested!=gear)engine.ShiftPlayerGear(requested);
    const auto translated=input::native::TranslatePlayerPedals(frame,speed,engine.Gear());
    controls.throttle=translated.throttle;
    controls.brake=translated.brake;
    controls.steering=translated.steering;
    if(afterDynamics) {
        engine.PublishPlayerControls(controls);
        impl_->published.gear=engine.Gear();
    }
}

void NativeDrivingVehicle::SetDriveGear(unsigned gear) {
    if(!impl_->ready) return;
    // 6920D0 is the direct transmission selector, including 0=reverse,
    // 1=neutral and 2=first forward gear, with its original clutch/delay rules.
    volatile int requested=std::bit_cast<int>(gear);
    impl_->engine.SelectGear(requested);
    impl_->published.gear=impl_->engine.Gear();
}
bool NativeDrivingVehicle::IsReversing() const {return impl_->engine.Gear()==0;}
unsigned NativeDrivingVehicle::DriveGear() const {return unsigned(impl_->engine.Gear());}
bool NativeDrivingVehicle::VisualNitrousActive() const {return impl_->engine.VisualNitrousActive();}
void NativeDrivingVehicle::EnableDragster(bool enabled,bool human) {
    impl_->engine.EnableDragster(enabled,human);
    impl_->engine.SetManualTransmission(impl_->manualSetting);
}
void NativeDrivingVehicle::SetTunings(std::span<const float,7> values) {
    // PVehicle::GetTunings670630 publishes this same seven-float row to
    // steering, suspension/aerodynamics and EngineRacer's owner interface.
    std::copy(values.begin(),values.end(),impl_->tunings.begin());
    impl_->hasTunings=true;
    impl_->engine.SetTunings(impl_->tunings.data());
    impl_->steering.SetTunings(impl_->tunings.data());
}
void NativeDrivingVehicle::ClearTunings() {
    impl_->hasTunings=false;
    impl_->engine.SetTunings(nullptr);
    impl_->steering.SetTunings(nullptr);
}
void NativeDrivingVehicle::StepDragLaunch(float dt,const DrivingControls& input,const DrivingWorld& world) {
    if(!impl_->ready||!impl_->engine.DragsterEnabled())return;
    // Staging is the live movement flag, not a suspension of dynamics.
    // ExecuteDynamics advances the preceding accumulators before the engine
    // and suspension consume this tick's controls. Advance consumes that
    // prepared phase once and retains the ordinary staged-body constraint.
    if(!impl_->drivingStepPrepared&&!impl_->BeginDrivingStep(dt,world))return;
    impl_->Advance(dt,input,world,false,nullptr,nullptr,true);
}
bool NativeDrivingVehicle::DragsterEnabled() const {return impl_->engine.DragsterEnabled();}
float NativeDrivingVehicle::DragsterHeat() const {return impl_->engine.DragsterHeat();}
float NativeDrivingVehicle::DragsterRpmFraction() const {return impl_->engine.DragsterRpmFraction();}
unsigned NativeDrivingVehicle::DragsterShiftGrade() const {return impl_->engine.DragsterShiftGrade();}
unsigned NativeDrivingVehicle::DragsterLastShiftGrade() const {return impl_->engine.DragsterLastShiftGrade();}
std::span<const ShiftEventPayload> NativeDrivingVehicle::ShiftEvents() const {return impl_->engine.Events();}
bool NativeDrivingVehicle::DragsterTotalled() const {
    return DragsterEnabled()&&DamageIsTotaled(impl_->copDamage.state.totaledDamage);
}
const std::array<float,3>& NativeDrivingVehicle::HalfExtents() const {return impl_->halfExtents;}
DrivingAvoidanceSnapshot NativeDrivingVehicle::AvoidanceSnapshot() const {
    auto& s=*impl_;
    DrivingAvoidanceSnapshot result;
    std::copy_n(s.physical.basis,16,result.matrix.begin());
    std::copy_n(s.physical.position,3,result.matrix.begin()+12);
    std::copy_n(s.physical.linearVelocity,3,result.velocity.begin());
    std::copy_n(s.body.extents,3,result.extent.begin());
    result.speed=static_cast<float>(s.body.Motion().Speed());
    return result;
}
bool NativeDrivingVehicle::Reset(const DrivingPose& pose,std::string& error) {
    auto replacement=std::make_unique<Impl>();
    if(!replacement->Initialize(impl_->attributes.ResourceRoot(),impl_->collectionKey,pose,error,
        impl_->resourceModel,impl_->upgradeLevels,impl_->traffic,impl_->suspensionKind,impl_->upgradeShares)) return false;
    const bool manual=impl_->manualSetting,stability=impl_->stabilitySetting,human=impl_->humanDriver;
    // A relocation retains the same car's health. A fresh Initialize constructs
    // a new owner and starts with its original undamaged state.
    replacement->copDamage=impl_->copDamage;
    replacement->damageOffWorld=impl_->damageOffWorld;
    replacement->visualDamageEnabled=impl_->visualDamageEnabled;
    // ResetToPose relocates the existing RBVehicle; it does not construct its timer.
    replacement->penetration=impl_->penetration;
    // Reset relocates the existing visual owner; Initialize creates a new one.
    replacement->flareHistory=impl_->flareHistory;
    const auto tunings=impl_->tunings;
    const bool hasTunings=impl_->hasTunings;
    const bool dragster=impl_->engine.DragsterEnabled(),dragHuman=impl_->engine.DragsterHuman();
    impl_=std::move(replacement);if(dragster)EnableDragster(true,dragHuman);
    if(hasTunings)SetTunings(tunings);
    SetPlayerSettings(manual,stability);SetHumanDriver(human);return true;
}
unsigned NativeDrivingVehicle::PenetrationSourceWord()const {return impl_->penetration.Source();}
void NativeDrivingVehicle::CompleteManualReset() {impl_->penetration.Set(1,2.f);}
bool NativeDrivingVehicle::PlaceOnGround(const DrivingWorld& world,std::string& error) {
    if(!impl_->ready || !world.scene || !world.scene->defaultSurface) {
        error="native driving ground placement requires a live collision scene";return false;
    }
    // PrepareGroundPlacement6858AF clears body motion before fitting the wheels.
    std::fill_n(impl_->physical.linearVelocity,3,0.f);
    std::fill_n(impl_->physical.angularRate,3,0.f);
    impl_->scene=world.scene;
    // PVehicle 685810's direct ground placement (6859AB..6859D5): the
    // requested ground height is lifted by motion.CopyDimensions().Y.
    float point[3];std::memcpy(point,impl_->physical.position,12);
    point[1]+=impl_->body.extents[1];
    float height,normal[3];
    const float requestedHeight=impl_->physical.position[1];
    bool placed=world::WorldHeightAtPoint(*world.scene,point,&height,normal);
    if(placed)impl_->physical.position[1]=height+impl_->body.extents[1];
    // Racer PVehicle6859DA..685EA1 fits four suspension anchors. The
    // no-suspension branch6859AB only places the collision box above ground.
    // The racer also needs its spring deflection and the local ground tilt.
    if(placed && !impl_->traffic)math::WithPrecision([&]<class Real>() {
        using Wide=math::Calculation;
        const auto r=[](Wide v){return math::RoundCalculation<Real>(v);};
        const auto f=[](Wide v){return math::StoreCalculation32(v);};
        float basis[16];
        math::Matrix4::BuildDirectionFrame(basis,impl_->physical.basis+8,nullptr);
        float corners[4][3]{},mean[3]{};
        world::WWorldPos cursor{};
        cursor.field_34_bits=std::bit_cast<unsigned>(impl_->body.extents[1]);
        const auto& chassis=impl_->Record(Ref::Chassis);
        const float force=f(r(Wide(impl_->physical.mass)*Float(impl_->Record(Ref::RigidBody).data()+0xf0)));
        bool found=true;
        for(unsigned i=0;i<4;++i) {
            const auto& anchor=impl_->Wheel(i).anchor.value;
            mean[0]=f(r(r(Wide(anchor[0])*.25f)+mean[0]));
            mean[2]=f(r(r(Wide(anchor[2])*.25f)+mean[2]));
            const float local[3]{anchor[0],0,anchor[2]};
            reinterpret_cast<const math::Matrix4*>(basis)->Rotate(local,corners[i]);
            for(unsigned j=0;j<3;++j)corners[i][j]=f(r(Wide(corners[i][j])+(j==1?height:point[j])));
            world::FindWorldFaceAtPoint(cursor,world.scene->instances,corners[i],true);
            if(!(cursor.field_30_bits&1)){found=false;continue;}
            // ISuspension+2C = BackwardsDragRate68D2C0; +64 = RideHeight68E530.
            const float spring=f(r(Wide(Float(chassis.data()+0x38+(i/2)*4))*175.1268f));
            const float compression=force<0?f(r(r(-Wide(1)/spring)*r(Wide(force)*.25f))):0;
            const float ride=f(r(Wide(Float(chassis.data()+0x18+(i/2)*4))*.0254f));
            const float offset=f(r(Wide(ride)-compression));
            corners[i][1]=f(r(r(world::WorldPositionHeight(cursor,corners[i])+offset)+impl_->body.extents[1]));
        }
        if(!found){placed=false;impl_->physical.position[1]=requestedHeight;return;}
        float front[3],rear[3],left[3],right[3];
        for(unsigned j=0;j<3;++j) {
            front[j]=f(r(r(Wide(corners[1][j])+corners[0][j])*.5f));
            rear[j]=f(r(r(Wide(corners[2][j])+corners[3][j])*.5f));
            left[j]=f(r(r(Wide(corners[2][j])+corners[0][j])*.5f));
            right[j]=f(r(r(Wide(corners[3][j])+corners[1][j])*.5f));
            basis[8+j]=f(r(Wide(front[j])-rear[j]));
            basis[j]=f(r(Wide(right[j])-left[j]));
        }
        // 685D01..685DCB uses 40FEB0 twice, followed by two 41EA60 crosses.
        math::VectorNormalization::IntoOrZero(basis+8,basis+8);
        math::VectorNormalization::IntoOrZero(basis,basis);
        math::VectorProducts::UnitCross(basis+8,basis,basis+4);
        math::VectorProducts::UnitCross(basis+4,basis+8,basis);
        float projected[3];
        reinterpret_cast<const math::Matrix4*>(basis)->Rotate(mean,projected);
        // Preserve the distinct float stores in 685DD0..685EA1.
        const Wide spanX=r(r(Wide(rear[0])+front[0])*.5f);
        const Wide spanY=r(r(Wide(rear[1])+front[1])*.5f);
        const float spanZ=f(r(r(Wide(rear[2])+front[2])*.5f));
        const Wide crossX=r(r(Wide(right[0])+left[0])*.5f);
        const float crossY=f(r(r(Wide(right[1])+left[1])*.5f));
        const float crossZ=f(r(r(Wide(right[2])+left[2])*.5f));
        const float centerX=f(r(r(crossX+spanX)*.5f));
        impl_->physical.position[0]=f(r(Wide(centerX)-projected[0]));
        impl_->physical.position[1]=f(r(r(r(Wide(crossY)+spanY)*.5f)-projected[1]));
        impl_->physical.position[2]=f(r(r(r(Wide(crossZ)+spanZ)*.5f)-projected[2]));
        impl_->body.Motion().SetOrientation(basis);
        reinterpret_cast<InertiaTensor*>(impl_->physical.referenceVector)->BuildWorldInverse(
            impl_->physical.basis,impl_->body.frameBasis);
    });
    impl_->physical.modelingState=0;
    impl_->worldPosition={};
    if(impl_->suspensionKind==DrivingSuspension::Simple) {
        impl_->ResetSimpleContacts();
    } else {
        auto& s=*impl_;s.scene=world.scene;
        float matrix[16];std::memcpy(matrix,s.physical.basis,sizeof matrix);
        std::copy_n(s.physical.position,3,matrix+12);matrix[15]=1.f;
        const float zero[3]{};unsigned loaded=0;
        // Racer Reset68E800 -> InitPosition671730 establishes the real
        // contact count before the preparatory PlaceCG68D800. Using the
        // constructor's zero count incorrectly selects its .5 fallback.
        math::WithPrecision([&]<class Real>{for(unsigned i=0;i<4;++i){
            auto& words=s.wheelWords[i];
            std::memset(words.data(),0,0x3c);
            words[0x34/4]=0x3ccccccdu; // WWorldPos449320 contact tolerance.
            for(unsigned offset:{0x3cu,0x40u,0x44u,0x48u,0x5cu,0x60u,0x64u,
                0x68u,0x78u,0x8cu,0x90u,0x94u,0xb0u,0xb4u,0xb8u,0xbcu,0xc0u})
                words[offset/4]=0;
            s.retainedSurfaces[i]=nullptr;
            auto& contact=s.contacts[i];contact.scene=world.scene;contact.surface=world.scene->defaultSurface;
            auto& wheel=*reinterpret_cast<SuspensionWheel*>(words.data());
            WheelPlacementArguments args{};
            args.spin=s.physical.angularRate;
            args.linearVelocity=s.physical.linearVelocity;
            args.matrixOrSink.pointer=matrix;
            args.centreOrSpeedSquared.pointer=zero;args.extra.bits=words[0xc4/4];
            args.bodyWorld=world.scene;args.travel.value=Real(s.halfExtents[1])+s.halfExtents[1];
            if(!wheel.PlaceContact(args,contact))continue;
            using math::Calculation;
            const auto r=[](Calculation value){return math::RoundCalculation<Real>(value);};
            const auto dot=r(r(r(Calculation(s.physical.basis[6])*wheel.groundNormal.value[2])+
                r(Calculation(s.physical.basis[5])*wheel.groundNormal.value[1]))+
                r(Calculation(s.physical.basis[4])*wheel.groundNormal.value[0]));
            const float factor=dot<1.f?std::max(0.f,math::StoreCalculation32(dot)):1.f;
            const auto ride=r(Calculation(Float(s.Record(Ref::Chassis).data()+0x18+(i/2)*4))*.0254f);
            const auto support=r(r(ride*factor)+wheel.penetration.value);
            if(support>0){wheel.compression.value=math::StoreCalculation32(support);++loaded;}
            else wheel.compression.bits=0;
        }});
        s.suspension.loadedWheels=loaded;
        CenterOfGravityArguments initialCenter{};
        s.chassis.PlaceCenterOfGravity(initialCenter);
    }
    impl_->Publish();
    if(!placed){error="native driving ground placement found no authored collision face";return false;}
    error.clear();return true;
}
bool NativeDrivingVehicle::RestoreStartPosition(const DrivingPose& pose,float speed,
        const DrivingWorld& world,std::string& error) {
    auto& s=*impl_;
    if(!s.ready || !world.scene || !world.scene->defaultSurface) {
        error="native start restoration requires a live vehicle and collision scene";return false;
    }
    // SaveStartPosition600540 stores position, forward and Speed(), not
    // the old velocity vector or the NIS body's pitch/roll.
    std::copy_n(pose.transform.data()+12,3,s.physical.position);
    float basis[16];math::Matrix4::BuildDirectionFrame(basis,pose.transform.data()+8,nullptr);
    s.body.Motion().SetOrientation(basis);
    // PlaceObjectFromMotion6A6FB0 discards the previous force/moment.
    // PlaceOnGround685810 resets the existing suspension contacts in place.
    std::fill_n(s.physical.accumulatedForce,3,0.f);
    std::fill_n(s.physical.accumulatedMoment,3,0.f);
    // RaceSession::PrepareDriver4169B0 invokes place68 as a void callback:
    // a ground miss still commits the requested pose and continues to speed94.
    // The precondition above distinguishes it from an invalid native owner.
    (void)PlaceOnGround(world,error);
    // PVehicle670210 follows placement and uses the newly fitted forward.
    SetSpeed(speed);
    error.clear();return true;
}
bool NativeDrivingVehicle::SetScriptedPose(const DrivingMatrix& matrix,bool snap,float seconds,
        const DrivingWorld& world,std::string& error) {
    auto& s=*impl_;
    if(!s.ready || !std::isfinite(seconds) || seconds<0) {
        error="invalid native scripted vehicle step";return false;
    }
    for(float value:matrix)if(!std::isfinite(value)) {
        error="nonfinite native scripted vehicle pose";return false;
    }
    if(!world.scene || !world.scene->defaultSurface){
        error="scripted vehicle requires a live collision scene";return false;
    }
    if(snap || !s.scriptedPlaced) {
        // SnapScriptedPose 691110 delegates to PVehicle::PlaceOnGround.
        std::copy_n(matrix.data()+12,3,s.physical.position);
        s.body.Motion().SetOrientation(matrix.data());
        // PlaceCar44B040 retries the snap on the next frame after a ground miss.
        const bool placed=PlaceOnGround(world,error);
        // 691110 sends SetSpeed(0) through IVehicle slot 0x94 before it
        // clears rigid-body motion, including when placement is retried.
        SetSpeed(0.f);
        std::fill_n(s.physical.linearVelocity,3,0);
        std::fill_n(s.physical.angularRate,3,0);
        s.scriptedPose=matrix;s.scriptedPlaced=placed;
        s.Publish();error.clear();return true;
    }
    // PublishScriptedMotion preserves physical position.Y, velocity.Y and
    // angularVelocity.X/Z. The animation's Y is only the placement query.
    math::WithPrecision([&]<class Real> {
        const auto after=math::TableAngleScrubbed(matrix[10],-matrix[8]);
        if(seconds>0.000001f) {
            const Real reciprocal=Real(1)/seconds;
            s.physical.linearVelocity[0]=static_cast<float>(reciprocal*(Real(matrix[12])-s.scriptedPose[12]));
            s.physical.linearVelocity[2]=static_cast<float>(reciprocal*(Real(matrix[14])-s.scriptedPose[14]));
            const float before=static_cast<float>(math::TableAngleScrubbed(s.scriptedPose[10],-s.scriptedPose[8]));
            const float rate=static_cast<float>(reciprocal);
            s.physical.angularRate[1]=static_cast<float>((after*6.2831855f-Real(before)*6.2831855f)*rate);
        } else {
            s.physical.linearVelocity[0]=s.physical.linearVelocity[2]=0;
            s.physical.angularRate[1]=0;
        }
        s.physical.position[0]=matrix[12];s.physical.position[2]=matrix[14];
        s.scriptedPose=matrix;
        // CorrectScriptedOrientation 691110: retain the physical pitch/roll
        // within the original 60/720-turn limit, then impose relative yaw.
        float frame[16];s.body.Motion().CopyTransform(frame);
        float cross[3];math::CrossIntoFirst(cross,frame+4,matrix.data()+4);
        const float sineX=std::clamp(cross[0],-1.f,1.f),sineZ=std::clamp(cross[2],-1.f,1.f);
        const float angleX=static_cast<float>(math::ArcSine(sineX)*0.15915494f);
        const auto angleZ=math::ArcSine(sineZ)*0.15915494f;
        const Real reach=Real(60.f)*0.0013888889f;
        const float upper=static_cast<float>(reach),lower=static_cast<float>(-reach);
        const auto keptZ=std::max(math::Calculation(lower),std::min(angleZ,math::Calculation(upper)));
        const float keptX=std::clamp(angleX,lower,upper);
        if(keptZ!=angleZ)math::TurnRowsAboutThirdAxis(frame,static_cast<float>(angleZ-keptZ),frame);
        if(keptX!=angleX)math::TurnRowsAboutFirstAxis(frame,static_cast<float>(Real(angleX)-keptX),frame);
        float inverse[16],relative[16];std::copy_n(frame,16,inverse);
        math::InvertRigidTransformInPlace(inverse);
        math::MultiplyMatricesBuffered(inverse,matrix.data(),relative);
        const float yaw=static_cast<float>(math::TableAngleScrubbed(relative[8],relative[10]));
        math::MakeTurnAboutSecondAxis(relative,yaw);
        math::MultiplyMatricesBuffered(relative,frame,frame);
        s.body.Motion().SetOrientation(frame);
    });
    s.Publish();error.clear();return true;
}
NativeCollisionBody NativeDrivingVehicle::ContactBody() {
    auto& s=*impl_;
    return {s.body,s.physical,s.collisionPrimitives.front().primitive,s.Record(Ref::RigidBody),s.services,false,false,s.collisionMass,&s.penetration};
}
bool NativeDrivingVehicle::ResolveContact(NativeCollisionBody other) {
    const auto begin=impl_->impacts.size();
    if(!impl_->ready || impl_->simplePhysicsActive || !ResolveNativeBodyContact(ContactBody(),other))return false;
    auto& damage=impl_->copDamage;
    // This consumer owns only real scenery/fragment contacts on police cars.
    // Car-car accounting remains with its existing pursuit consumer.
    if(damage.enabled && damage.observed && other.body.kind==2) {
        const auto distance=math::geometry::Distance3DRaw(impl_->physical.position,damage.observer.data(),false);
        for(std::size_t i=begin;i<impl_->impacts.size();++i)
            ApplyMechanicalCopCollision(damage.state,damage.parameters,impl_->body.Motion(),impl_->physical.mass,
                CollisionIdentity(),impl_->impacts[i],distance,other.noCarDamage,
                other.body.IsImmobile(),other.physical.mass);
    }
    impl_->Publish();
    return true;
}
bool NativeDrivingVehicle::Impl::Collide(Impl& other) {
    if(!ready || !other.ready || simplePhysicsActive || other.simplePhysicsActive)return false;
    NativeCollisionBody first{body,physical,collisionPrimitives.front().primitive,Record(Ref::RigidBody),services,false,false,collisionMass,&penetration};
    NativeCollisionBody second{other.body,other.physical,other.collisionPrimitives.front().primitive,other.Record(Ref::RigidBody),other.services,false,false,other.collisionMass,&other.penetration};
    if(!ResolveNativeBodyContact(first,second))return false;
    Publish();
    other.Publish();
    return true;
}
unsigned NativeDrivingVehicle::ResolveContacts(std::span<NativeDrivingVehicle* const> cars,
                                               std::vector<NativeDrivingVehicle*>* firstCarContacts) {
    if(firstCarContacts)firstCarContacts->clear();
    unsigned contacts=0;
    for(std::size_t i=0;i<cars.size();++i) for(std::size_t j=i+1;j<cars.size();++j)
        if(cars[i] && cars[j] && cars[i]!=cars[j] && cars[i]->impl_->Collide(*cars[j]->impl_)) {
            ++contacts;
            if(i==0 && firstCarContacts)firstCarContacts->push_back(cars[j]);
        }
    return contacts;
}
std::span<const WorldCollisionEvent> NativeDrivingVehicle::CollisionEvents()const{return impl_->impacts;}
std::uintptr_t NativeDrivingVehicle::CollisionIdentity()const{return reinterpret_cast<std::uintptr_t>(&impl_->body);}
const DrivingState& NativeDrivingVehicle::State()const{return impl_->published;}
DrivingMatrix NativeDrivingVehicle::CameraAnchorFrame()const {
    auto frame=impl_->published.body;
    // CDActionDrive::UpdateFollowSurface (472D86..472EB1) takes the live
    // CollisionBody::GetCenterOfGravity (670DB0), clears its lateral axis,
    // rotates it through the rigid body and adds GetPosition (671180).
    float offset[]{0,impl_->body.pivotOffset[1],impl_->body.pivotOffset[2]};
    reinterpret_cast<const math::Matrix4*>(frame.data())->Rotate(offset,offset);
    math::WithPrecision([&]<class Real>() {
        for(unsigned i=0;i<3;++i)frame[12+i]=static_cast<float>(Real(frame[12+i])+offset[i]);
    });
    return frame;
}
DrivingMatrix NativeDrivingVehicle::CinematicAnchorFrame()const {
    auto frame=impl_->published.body;
    // CDActionIce::PlaceBoundCar (constructor 47A850): GetCenterOfGravity,
    // ConvertLocalToWorld(false), then GetPosition. Unlike CDActionDrive,
    // this path does not clear the lateral centre-of-gravity component.
    float offset[]{impl_->body.pivotOffset[0],impl_->body.pivotOffset[1],impl_->body.pivotOffset[2]};
    reinterpret_cast<const math::Matrix4*>(frame.data())->Rotate(offset,offset);
    math::WithPrecision([&]<class Real>() {
        for(unsigned i=0;i<3;++i)frame[12+i]=static_cast<float>(Real(frame[12+i])+offset[i]);
    });
    return frame;
}
DrivingCameraShakeInputs NativeDrivingVehicle::CameraShakeInputs(const world::NativeTrackCollision* collision)const {
    auto& s=*impl_;DrivingCameraShakeInputs out;
    if(s.traffic)return out;
    // BeginFollowFrame installs SharedSurface each frame. Replace it with
    // WWorldPos+38 only while the real suspension reports all four contacts.
    const void* surface=collision && s.published.loadedWheels==4?s.worldPosition.field_38:nullptr;
    if(surface!=s.cameraShakeSurface){
        s.cameraShakeSurface=surface;s.cameraShakeSurfaceKey=0x90a4d09au;
        if(surface)if(const unsigned key=collision->SurfaceCollectionKey(surface))s.cameraShakeSurfaceKey=key;
    }
    // These authored surface pairs are immutable in the existing attribute
    // owner. Neither its lookup nor the pointer-to-key scan repeats at rest.
    auto [values,inserted]=s.cameraShakeSurfaceValues.try_emplace(s.cameraShakeSurfaceKey);
    if(inserted)for(unsigned i=0;i<2;++i){
        const auto value=s.attributes.Value(0xfb111fefu,s.cameraShakeSurfaceKey,0xf0c9e498u,i);
        if(value.size()>=4)std::memcpy(&values->second[i],value.data(),4);
        // Missing GetValuePtr uses the original zero DefaultValuePtr(4).
    }
    out.surface=values->second;
    out.nitrous=s.engine.VisualNitrousActive();
    const auto& activeInput=s.scriptedDynamics?s.scriptedInput:s.input;
    out.braking=activeInput.brake>0 || activeInput.handbrake>0;
    out.groundContact=s.published.loadedWheels>0; // CDActionDrive472D86..472EB1: anchor+C0.
    if(out.groundContact) {
        // CDActionDrive 472F39: IVehicle +98 is GetAbsoluteSpeed, +B0 GetSlipAngle.
        const float speedFactor=math::InverseLerp_401ae0(s.vehicleSpeed.absoluteSpeed,10.f,20.f);
        const float degrees=math::StoreCalculation32(math::Calculation(std::abs(s.vehicleSpeed.slipAngle))*360.f);
        out.lean=math::StoreCalculation32(math::Calculation(math::InverseLerp_401ae0(degrees,0.f,90.f))*speedFactor);
    }
    const auto& engine=s.engine.Engine();
    out.nearRedline=engine.rpmLimits && engine.rpmLimits->maximum-500.f<engine.displayRpm;
    return out;
}
bool NativeDrivingVehicle::SabotageEngine(float delay){return impl_->engine.Sabotage(delay);}
bool NativeDrivingVehicle::HasInduction() const {return impl_->engine.HasInduction();}
float NativeDrivingVehicle::InductionPressure() const {return impl_->engine.InductionPressure();}
bool NativeDrivingVehicle::EngineBlown()const{return impl_->engine.EngineBlown();}
bool NativeDrivingVehicle::EnableCopDamage(std::string& error) {
    const auto& bytes=impl_->Record(Ref::Damage);
    if(bytes.size()<sizeof(DamageParameters)){error="missing authored cop damage parameters";return false;}
    auto& damage=impl_->copDamage;
    std::memcpy(&damage.parameters,bytes.data(),sizeof(damage.parameters));
    damage.enabled=true;
    error.clear();
    return true;
}
void NativeDrivingVehicle::SetDamageObserver(const float* position) {
    std::copy_n(position,3,impl_->copDamage.observer.begin());
    impl_->copDamage.observed=true;
}
void NativeDrivingVehicle::TotalCopDamage() {
    auto& damage=impl_->copDamage;
    if(!damage.enabled || !(damage.state.totaledDamage<1.0f))return;
    // The cop's CanDamageZones68C210 is true. Publish the zone word with
    // health; the visual getter and renderer consume this owner directly.
    damage.state.zoneDamage=(damage.state.zoneDamage&0xc0000000u)|0x36db6db6u;
    damage.state.totaledDamage=1.0f;
}
void NativeDrivingVehicle::SetVisualDamageEnabled(bool enabled){impl_->visualDamageEnabled=enabled;}
unsigned NativeDrivingVehicle::RawZoneDamage() const{return impl_->copDamage.state.zoneDamage;}
unsigned NativeDrivingVehicle::ZoneDamage() const{
    // DamageVehicle68C200 is unconditional; DamageRacer68CD10 calls68CD40.
    return impl_->traffic||impl_->copDamage.enabled||impl_->visualDamageEnabled?RawZoneDamage():0u;
}
float NativeDrivingVehicle::MechanicalDamage() const {return impl_->copDamage.state.totaledDamage;}
bool NativeDrivingVehicle::IsDestroyed() const {return DamageIsTotaled(impl_->copDamage.state.totaledDamage);}
bool NativeDrivingVehicle::WheelGrounded(unsigned wheel)const {
    if(wheel>=4)return false;
    wheel=wheel<2?wheel:5-wheel;
    // ISuspension::TireOnGround6A9650 tests positive compression at 78.
    return wheel<4 && reinterpret_cast<const wheel_forces::Wheel*>(impl_->wheelWords[wheel].data())->compression.value>0;
}
DrivingSkidWheel NativeDrivingVehicle::SkidWheel(unsigned wheel)const {
    DrivingSkidWheel sample;
    if(wheel>=4 || impl_->simplePhysicsActive)return sample;
    const unsigned physical=wheel<2?wheel:5-wheel;
    const bool simple=impl_->suspensionKind==DrivingSuspension::Simple;
    sample.grounded=WheelGrounded(wheel);
    if(sample.grounded) {
        // ISuspension38=GetWheelSkid6A9530;30=GetWheelSlip6A94F0;
        //34=GetToleratedSlip6A9510. 6B6FB0 stores |slip| before subtraction.
        // SuspensionSimple's corresponding slots6AC260/6AC200/6AC220
        // read EC/E8/118 (vtable8ABB80+B0), rather than Racer's fields.
        sample.lateral=std::fabs(std::bit_cast<float>(impl_->wheelWords[physical][(simple?0xec:0x130)/4]));
        volatile float slip=std::fabs(std::bit_cast<float>(impl_->wheelWords[physical][(simple?0xe8:0xf0)/4]));
        const float limit=std::bit_cast<float>(impl_->wheelWords[physical][(simple?0x118:0x124)/4]);
        if(slip>limit)sample.forward=math::WithPrecision([&]<class Real>() {
            return math::StoreCalculation32(Real(slip)-Real(limit));
        });
    }
    sample.width=impl_->skidWidths[wheel];
    return sample;
}
std::optional<DrivingSoundWheels> NativeDrivingVehicle::SoundWheels(const world::NativeTrackCollision* collision) const {
    auto& self=*impl_;
    if(!self.ready||!collision)return {};
    struct Restore {platform::NativeFpMode previous=platform::NativeFpMode::Capture();~Restore(){previous.Apply();}} restore;
    platform::NativeFpMode::ApplyDeviceMode();
    // The suspension publishes before its first physics step and after Reset.
    // Use the owning world's real default surface until a wheel has a contact.
    const auto& scene=collision->Scene();
    DrivingSoundWheels result;
    const bool simple=self.suspensionKind==DrivingSuspension::Simple;
    const auto surfaceSound=[&](unsigned key){
        const auto value=self.attributes.Value(0xfb111fefu,key,0xd377b339u);
        // Both real surface lookups use DefaultValuePtr(4) for a missing field.
        unsigned word=0;if(value.size()>=4)std::memcpy(&word,value.data(),4);return word;
    };
    for(unsigned source=0;source<4;++source){
        const unsigned lane=source<2?source:5-source;
        auto& wheel=result.wheels[lane];const auto& words=self.wheelWords[source];
        wheel.slip=std::bit_cast<float>(words[(simple?0xe8:0xf0)/4]);
        wheel.toleratedSlip=std::bit_cast<float>(words[(simple?0x118:0x124)/4]);
        wheel.skid=std::bit_cast<float>(words[(simple?0xec:0x130)/4]);
        const float level=std::bit_cast<float>(words[(simple?0x108:0x110)/4]);
        wheel.magnitude=math::WithPrecision([&]<class Real>{return math::StoreCalculation32(
            math::RoundCalculation<Real>(math::Calculation(1.f)-level));});
        wheel.reading=std::bit_cast<float>(words[0xd4/4]);
        wheel.grounded=self.Wheel(source).compression.value>0;
        wheel.tireState=static_cast<unsigned char>(self.tyreDamage[source]);
        const void* const surface=self.retainedSurfaces[source]?self.retainedSurfaces[source]:scene.defaultSurface;
        wheel.surfaceKey=collision->SurfaceCollectionKey(surface);
        wheel.surfaceSound=surfaceSound(wheel.surfaceKey);
    }
    result.blockedSurfaceSound=surfaceSound(0x8ee645b3u);
    // SimSurface_InitSystem6E9790 binds this authored shared collection.
    result.sharedSurfaceKey=0x90a4d09au;
    result.sharedSurfaceSound=surfaceSound(result.sharedSurfaceKey);
    result.understeer=math::StoreCalculation32(self.chassis.CalculateUndersteerFactor());
    result.oversteer=math::StoreCalculation32(self.chassis.CalculateOversteerFactor());
    return result;
}
float NativeDrivingVehicle::WheelRadius(unsigned wheel)const {
    if(wheel>=4)return 0;
    wheel=wheel<2?wheel:5-wheel;
    return wheel<4?std::bit_cast<float>(impl_->wheelWords[wheel][0xc4/4]):0;
}
unsigned NativeDrivingVehicle::WheelDamage(unsigned wheel)const{if(wheel>=4)return 0;wheel=wheel<2?wheel:5-wheel;return impl_->tyreDamage[wheel];}
bool NativeDrivingVehicle::PunctureWheel(unsigned wheel) {
    if(wheel>=4)return false;
    wheel=wheel<2?wheel:5-wheel;
    if(wheel>=4||impl_->tyreDamage[wheel])return false;
    impl_->tyreDamage[wheel]=1;impl_->tyreBlowoutTime[wheel]=.5f;
    return true;
}
bool NativeDrivingVehicle::GameBreakerRejected(unsigned query)const {
    // PVehicle+AC queries BC/20/5C: animation6881F0, byte688110 and
    // asset readiness6691D0. Construction689020 initializes staging15D=0.
    if(query==0)return impl_->scriptedDynamics;
    if(query==1)return impl_->staging;
    return !impl_->ready;
}
void NativeDrivingVehicle::SetGameBreaker(bool enabled) {
    // EPursuitBreaker641670 -> RBVehicle6B7C60. The input is mass*2,
    // rather than a speed change; zero releases the collision override.
    impl_->collisionMass=enabled?math::WithPrecision([&]<class Real>() {
        return math::StoreCalculation32(Real(impl_->physical.mass)*Real(2));
    }):0;
}
void NativeDrivingVehicle::BindGameBreakerCharge(void* owner,void(*charge)(void*,float)) {
    impl_->steering.BindGameBreakerCharge(owner,charge);
}
const DrivingParameters& NativeDrivingVehicle::Parameters()const{return impl_->parameters;}
std::optional<DrivingSoundEngine> NativeDrivingVehicle::SoundEngine() const {
    return impl_->engine.SoundPublication();
}
const attrib::NativeDrivingAttributes& NativeDrivingVehicle::Attributes()const{return impl_->attributes;}
} // namespace nfs::car
