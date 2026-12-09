#include "game/world/collision/native_scenery_physics.h"
#include "game/world/collision/scenery_causality.h"
#include "game/world/scenery/native_scenery_sequences.h"
#include "game/sim/clock.h"
#include "game/world/collision/native_track_collision.h"
#include "game/render/resources/native_track_archive.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/car/physics/native_collision_body.h"
#include "game/car/physics/rigidbody_frame.h"
#include "game/car/physics/rigidbody_dynamics.h"
#include "game/car/physics/rigidbody_motion.h"
#include "game/car/physics/rigidbody_geometry.h"
#include "game/car/physics/collision_geometry.h"
#include "game/car/physics/rigidbody_world_collision.h"
#include "game/physics/broadphase/sweep.h"
#include "game/math/transforms/transform.h"
#include "game/math/legacy/geometry_extra.h"
#include "game/math/vectors/vector_operations.h"
#include "game/math/calculation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/legacy/lengthof.h"
#include "core/hash.h"
#include "game/string/string.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <unordered_map>
#include <unordered_set>
#include <limits>

namespace nfs::world {
namespace {
using namespace car;
unsigned Word(const void* p) {
    unsigned value;
    std::memcpy(&value,p,4);
    return value;
}
float Float(const void* p) { return std::bit_cast<float>(Word(p)); }
short Short(const void* p) {
    short value;
    std::memcpy(&value,p,2);
    return value;
}
using Matrix=std::array<float,16>;
std::uint64_t BodyKey(unsigned record,unsigned part=~0u){return (std::uint64_t(record)<<32)|part;}
constexpr Matrix sceneryToSimulation{0,0,1,0, -1,0,0,0, 0,1,0,0, 0,0,0,1};
constexpr Matrix simulationToScenery{0,-1,0,0, 0,0,1,0, 1,0,0,0, 0,0,0,1};
Matrix Multiply(const Matrix& a,const Matrix& b) {
    Matrix result;
    math::MultiplyMatricesBuffered(a.data(),b.data(),result.data());
    return result;
}
Matrix InverseRigid(const Matrix& value) {
    Matrix result{};
    for(unsigned i=0;i<3;++i)
        for(unsigned j=0;j<3;++j)result[i*4+j]=value[j*4+i];
    result[15]=1;
    for(unsigned i=0;i<3;++i)
        for(unsigned j=0;j<3;++j)result[12+i]-=value[12+j]*result[j*4+i];
    return result;
}
} // namespace
struct NativeSceneryPhysicsBody {

    unsigned collectionKey=0,sceneryRecord=0,surfaceKey=0;
    int cost=0;
    unsigned sourceModelParent=~0u;
    unsigned boundsKey=0,boundsEntry=0;
    std::uintptr_t sequenceOwner=0;
    SceneryCausality causality;
    struct Notice {unsigned key;float time;};
    std::vector<Notice> notices;
    struct NoticePort {const std::uintptr_t* table=nullptr;NativeSceneryPhysicsBody* owner=nullptr;};
    std::array<std::uintptr_t,30> sourceMethods{};
    std::array<std::uintptr_t,14> sinkMethods{};
    NoticePort sourcePort{},sinkPort{};
    bool active=false,enabled=true,noCarEffect=false;
    bool noCarDamage=false;
    bool pairReady=false,sweepRegistered=false;
    std::uint64_t activationOrder=0;
    physics::SweepBox sweep{};
    ~NativeSceneryPhysicsBody() {if(sweepRegistered)sweep.Detach();}

    std::vector<WorldCollisionEvent> impacts;
    NativeTrackCollision::Query collisionQuery;
    RigidBody body{};
    RigidBodyState physical{},*current=&physical;
    RigidBodyPrimitive primitive{};
    struct Shape {RigidBodyPrimitive primitive{};unsigned surfaceKey=0;};
    std::vector<Shape> shapes;
    std::array<unsigned char,0x104> policy{};
    Matrix initial{},inverseInitial{};
    render::NativeTrackInstance authored{};
    WWorldPos position{};
    std::vector<GroundCollisionMesh> meshes;
    std::array<std::uintptr_t,43> motionMethods{};
    std::array<std::uintptr_t,21> bodyMethods{};
    std::array<std::uintptr_t,32> collisionMethods{};
    std::array<std::uintptr_t,14> frameMethods{};
    struct Services final : WorldCollisionServices {
        NativeSceneryPhysicsBody& self;
        BoundCollisionSurface shared{};
        explicit Services(NativeSceneryPhysicsBody& value):self(value) {}
        const float* Coefficient(RigidBody&,unsigned offset,unsigned index) override {
            const auto* at=self.policy.data()+offset;
            const unsigned count=Word(at)>>16;
            return reinterpret_cast<const float*>(at+8+(index<count?index:0)*4);
        }
        BoundCollisionSurface BindSurface(const void* collection) override {
            const auto* at=static_cast<const unsigned char*>(collection);
            return {collection,Float(at+0xe0),Float(at+0xe8),nullptr};
        }
        BoundCollisionSurface& SharedSurface() override { return shared; }
        void ReleaseSurface(BoundCollisionSurface&) override {}
        void PlaceContact(RigidBody&,BoundCollisionSurface&,WorldContact&,CollisionFrame& frame) override {
            frame.SetInertiaDiagonal(self.policy.data()+0x20);
        }
        std::uintptr_t Identity(RigidBody& value) override {
            return reinterpret_cast<std::uintptr_t>(&value);
        }
        void ReportOffset(RigidBody& value,float* point) override {
            value.Motion().TransformWorldPoint(point,0);
        }
        void Publish(const WorldCollisionEvent& event) override {self.impacts.push_back(event);}
    } services{*this};
    static RigidBody& FrameBody(void* face) {
        return *reinterpret_cast<RigidBody*>(static_cast<unsigned char*>(face)-offsetof(RigidBody,articulationSecondaryTable));
    }
    NativeCollisionBody Contact() {
        auto& representative=shapes.empty()?primitive:shapes.front().primitive;
        return {body,physical,representative,policy,services,noCarEffect,noCarDamage};
    }
    void LinkPrimitives() {
        auto* sentinel=reinterpret_cast<RigidBodyPrimitive*>(&body.geometryList);
        body.geometryList.next=body.geometryList.previous=sentinel;
        body.broadphaseRadius=0;
        body.primitiveCount=0;
        const auto link=[&](RigidBodyPrimitive& primitive) {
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
        };
        if(shapes.empty())link(primitive);
        else for(auto& shape:shapes)link(shape.primitive);
        physical.radius=body.broadphaseRadius;
        RefreshPrimitiveCenters();
    }
    void RefreshPrimitiveCenters() {
        auto* end=reinterpret_cast<RigidBodyPrimitive*>(&body.geometryList);
        for(auto* primitive=static_cast<RigidBodyPrimitive*>(body.geometryList.next);
            primitive!=end;primitive=primitive->next) {
            reinterpret_cast<const math::Matrix4*>(physical.basis)->Rotate(primitive->offset,primitive->previousCenter);
            math::WithPrecision([&]<class Real>() {
                for(unsigned i=0;i<3;++i)
                    primitive->previousCenter[i]=Real(primitive->previousCenter[i])+physical.position[i];
            });
        }
    }

    Matrix Transform() const {
        Matrix result;
        std::copy_n(physical.basis,16,result.begin());
        std::copy_n(physical.position,3,result.begin()+12);
        return result;
    }
    void InitializeInterfaces() {
        const auto address=[](auto method){return reinterpret_cast<std::uintptr_t>(method);};
        // 66A310 delegates to 699D60 when the body has no articulation.
        bodyMethods[0x40/4]=address(+[](void* p)->bool{return BodyCollisionRules::CanSleep(p);});
        bodyMethods[0x4c/4]=address(+[](void* p)->bool{return static_cast<RigidBody*>(p)->CanCollideWithWorld();});
        bodyMethods[0x50/4]=address(+[](void* p)->bool{return static_cast<RigidBody*>(p)->CanCollideWithGround();});
        body.table=reinterpret_cast<std::uintptr_t>(bodyMethods.data());
        motionMethods[0xa4/4]=address(+[](void* p,float* v,int flag){static_cast<RigidBodyMotion*>(p)->TransformWorldPoint(v,flag);});
        motionMethods[0xa0/4]=address(+[](void* p,float* v,int flag){static_cast<RigidBodyMotion*>(p)->TransformLocalVector(v,flag);});
        motionMethods[0x94/4]=address(+[](void* p,const float* v){static_cast<RigidBodyDynamics*>(p)->AddTorque(v);});
        motionMethods[0x8c/4]=address(+[](void* p,const float* v){static_cast<RigidBodyDynamics*>(p)->AddLinearForce(v);});
        // AddForceAt6977F0 -> PrepareRecord -> Detach697050 uses these two
        // persistent source/sink callbacks, owned by this physical instance.
        sourcePort={sourceMethods.data(),this};sinkPort={sinkMethods.data(),this};
        sourceMethods[29]=address(+[](void* p)->void* {return &static_cast<NoticePort*>(p)->owner->sinkPort;});
        sinkMethods[13]=address(+[](void* p,unsigned key,float time,unsigned,unsigned) {
            static_cast<NoticePort*>(p)->owner->notices.push_back({key,time});
        });
        body.simable=&sourcePort;
        motionMethods[1]=address(+[](void* p)->void* {
            auto* body=reinterpret_cast<RigidBody*>(static_cast<unsigned char*>(p)-offsetof(RigidBody,motionTable));
            return body->simable;
        });
        body.motionTable=reinterpret_cast<std::uintptr_t>(motionMethods.data());
        collisionMethods[0x7c/4]=address(+[](void* p)->unsigned {
            auto* owner=reinterpret_cast<RigidBody*>(static_cast<unsigned char*>(p)-offsetof(RigidBody,collisionTable));
            // 671030: signed count of the accepted ground probes at state+5C.
            return static_cast<unsigned>(static_cast<signed char>(owner->state[0]->unknown_5c));
        });
        body.collisionTable=reinterpret_cast<std::uintptr_t>(collisionMethods.data());
        frameMethods[0]=address(+[](void* p)->const float*{return FrameBody(p).state[0]->position;});
        frameMethods[2]=address(+[](void* p)->const float*{return FrameBody(p).state[0]->angularRate;});
        frameMethods[4]=address(+[](void* p)->const float*{return FrameBody(p).state[0]->linearVelocity;});
        frameMethods[6]=address(+[](void* p)->const void*{return FrameBody(p).state[0]->basis;});
        frameMethods[10]=address(+[](void* p)->const float*{return reinterpret_cast<const float*>(FrameBody(p).state[0]->referenceVector);});
        frameMethods[11]=address(+[](void* p)->math::Calculation{return FrameBody(p).state[0]->mass;});
        frameMethods[12]=address(+[](void* p)->const float*{return FrameBody(p).pivotOffset;});
        frameMethods[13]=address(+[](void* p)->unsigned char{return FrameBody(p).IsImmobile();});
        body.articulationSecondaryTable=reinterpret_cast<std::uintptr_t>(frameMethods.data());
    }
    void Step(float dt,NativeTrackCollision& world) {
        body.worldCollider=&world.Collider(collisionQuery,body.colliderWord);
        primitive.surfaceCollection=reinterpret_cast<std::uintptr_t>(world.SurfaceCollection(surfaceKey));
        for(auto& shape:shapes)
            shape.primitive.surfaceCollection=reinterpret_cast<std::uintptr_t>(world.SurfaceCollection(shape.surfaceKey));
        services.shared=services.BindSurface(world.Scene().defaultSurface);
        RigidBody::BeginSimulationStep();
        RigidBodyFrameCycle frame(body);
        RigidBodyWorldCollisionContext context{world.Collider(collisionQuery,body.colliderWord),world.Refresh(collisionQuery),world.Scene(),position,
            world.WorldBoxes(),meshes,services};
        frame.BeginFrame(std::bit_cast<unsigned>(dt));
        frame.EndFrame(context,dt);
        RigidBody::EndSimulationStep();
    }
};
struct NativeSceneryPhysics::State {
    attrib::NativeAttributeAccess attributes;
    NativeScenerySequences sequences;
    std::uintptr_t nextSequenceOwner=1;
    const render::NativeTrackArchive* archive=nullptr;
    // These roots own only existing activated scenery bodies; they never
    // register dormant archive placements or the separately owned car pass.
    physics::SweepEndpoint* sweepX=nullptr;
    physics::SweepEndpoint* sweepZ=nullptr;
    physics::SweepSpace sweep{&sweepX,&sweepZ};
    std::uint64_t nextActivationOrder=0;
    std::unordered_map<std::uint64_t,std::unique_ptr<NativeSceneryPhysicsBody>> bodies;
    std::unordered_map<std::uintptr_t,NativeSceneryPhysicsBody*> bodyIdentities;
    void Activate(NativeSceneryPhysicsBody& body) {
        if(!body.active)body.activationOrder=nextActivationOrder++;
        body.active=true;
    }
    std::unordered_map<unsigned,unsigned> partMarks;
    std::unordered_set<unsigned> fragmented;
    std::vector<NativeSceneryContact> contacts;
    std::vector<NativeSceneryBreakerZone> breakerZones;
    std::uintptr_t playerIdentity=0;
    std::unordered_map<std::uintptr_t,SceneryCausality> vehicleCauses;
    float lastGameplayMoment=0;
    std::vector<NativeSceneryMomentStream> momentStreams;
    std::vector<NativeSceneryRaceNis> raceNisEvents;
    struct Explosion {
        std::uintptr_t owner=0;
        unsigned flags=0;
        bool includeOwner=false,secondary=false;
        float speed=0,radius=0,maximum=0;
        std::array<float,3> position{};
    };
    std::vector<Explosion> explosions;
    std::vector<NativeSceneryVisualEffect> visualEffects;
    std::unordered_map<unsigned,unsigned> placementRecords;
    std::unordered_set<unsigned> processed;
    std::unordered_map<unsigned,bool> roadblockProps;
    std::vector<unsigned> spikeHits;
    struct SceneModel {
        render::NativeTrackInstance authored;
        unsigned collectionKey=0;
        render::NativeTrackPhysicsPlacement placement;
        Matrix initial{};
        std::uintptr_t sequenceOwner=0;
        bool subscribed=false,hidden=false;
        SceneryCausality causality;
    };
    std::unordered_map<unsigned,SceneModel> models;
    std::unordered_map<std::uintptr_t,unsigned> sequenceModels;
    std::vector<unsigned> modelOrder;
    const unsigned char* Marker(std::uintptr_t owner,unsigned key) const {
        // 620C60 -> 66A6A0 uses the source model's descriptor. Preserve its
        // resource key and selected entry across Archive::Load vector rebuilds.
        unsigned boundsKey=0,descriptor=0;bool found=false;
        if(const auto model=sequenceModels.find(owner);model!=sequenceModels.end()) {
            boundsKey=models.at(model->second).placement.boundsKey;found=true;
        } else for(const auto& [bodyKey,body]:bodies)if(body->sequenceOwner==owner) {
            boundsKey=body->boundsKey;descriptor=body->boundsEntry;found=true;break;
        }
        if(!found)return nullptr;
        const auto* bounds=archive->PhysicsBounds(boundsKey);
        if(!bounds || descriptor>=bounds->records.size())return nullptr;
        const auto* root=bounds->records[descriptor].data();
        const int first=Short(root+0x1e);const unsigned count=root[0x16];
        if(first<0 || unsigned(first)>bounds->records.size() || count>bounds->records.size()-unsigned(first))return nullptr;
        for(unsigned n=0;n<count;++n) {
            const auto* candidate=bounds->records[unsigned(first)+n].data();
            if(Word(candidate+0x28)==key)return candidate;
        }
        return nullptr;
    }
    Matrix ModelTransform(unsigned record) const {
        const auto& model=models.at(record);
        const auto& world=model.initial;
        const auto body=bodies.find(BodyKey(record));
        if(body==bodies.end() || !body->second->active)return world;
        const auto& physical=*body->second;
        // Matrix66B4A0 prefers the live attached simulation body. Its
        // matrix is centred at the body, unlike the independent draw pivot.
        return physical.Transform();
    }

    bool NoticeSceneryCause(NativeSceneryPhysicsBody& object,const SceneryCausality& source,
                            unsigned flags,bool first,float now,bool directPlayerContact=false){
        bool recent=false;
        if(!TransferSceneryCausality(object.causality,source,flags,first,
                                    object.body.kind,now,recent))return false;
        const auto model=models.find(object.sceneryRecord);
        if(model!=models.end() && model->second.sequenceOwner==object.sequenceOwner)
            model->second.causality=object.causality;
        if(recent && object.causality.vehicle==playerIdentity)
            contacts.push_back({reinterpret_cast<std::uintptr_t>(&object),object.collectionKey,
                                object.cost,object.sourceModelParent==~0u,directPlayerContact});
        return true;
    }
    void ReportSceneryContact(NativeSceneryPhysicsBody& firstObject,
                             NativeSceneryPhysicsBody& secondObject,std::size_t begin){
        const auto firstIdentity=reinterpret_cast<std::uintptr_t>(&firstObject.body);
        const auto secondIdentity=reinterpret_cast<std::uintptr_t>(&secondObject.body);
        const float now=sim::SimulationClock::ElapsedSeconds();
        for(std::size_t i=begin;i<firstObject.impacts.size();++i){
            const auto& event=firstObject.impacts[i];
            const bool first=event.firstIdentity==firstIdentity && event.secondIdentity==secondIdentity;
            const bool second=event.secondIdentity==firstIdentity && event.firstIdentity==secondIdentity;
            if(!first && !second)continue;
            if(!NoticeSceneryCause(firstObject,secondObject.causality,event.flags,first,now))
                NoticeSceneryCause(secondObject,firstObject.causality,event.flags,!first,now);
        }
    }
    void ReportVehicleContact(NativeSceneryPhysicsBody& object,std::size_t begin,
                              std::uintptr_t vehicle,bool player){
        const auto identity=reinterpret_cast<std::uintptr_t>(&object.body);
        const float now=sim::SimulationClock::ElapsedSeconds();
        auto& vehicleCause=vehicleCauses[vehicle];
        if(player)vehicleCause={vehicle,now};
        for(std::size_t i=begin;i<object.impacts.size();++i){const auto& event=object.impacts[i];
            const bool first=event.firstIdentity==identity;
            if(!first && event.secondIdentity!=identity)continue;
            const auto other=first?event.secondIdentity:event.firstIdentity;
            if(other!=vehicle)continue;
            bool recent=false;
            if(!NoticeSceneryCause(object,vehicleCause,event.flags,first,now,player)) {
                // The reverse direction can give an unclaimed patrol the
                // player's existing cause. Do not replace it with that patrol
                // or refresh its age when the next fragment is contacted.
                TransferSceneryCausality(vehicleCause,object.causality,event.flags,
                                        !first,1u,now,recent);
            }
        }
    }
    bool Make(const render::NativeTrackPhysicsPlacement& placement,
              const render::NativeTrackPhysicsBounds& bounds,std::string& error,unsigned selected=0,unsigned part=~0u,bool explicitWake=false) {
        const auto& image=attributes.image;
        const auto* collection=image.Find(nfs::HashString("smackable"),placement.collectionKey);
        if(!collection || !image.Range(collection->base,0x20) || selected>=bounds.records.size())return true;
        const float mass=std::bit_cast<float>(image.Word(collection->base+0x14));
        // Factory6895A0 declines a zero-mass smackable.
        if(mass<=1.e-6f)return true;
        // Reset6778F0 clears trigger flag100 for this authored override.
        // This gates automatic body passes, not explicit Wake/Fragment events.
        if(part==~0u && !explicitWake && attributes.Flag(*collection,0x73c58cbfu))return true;
        const auto reference=attributes.Value(*collection,nfs::HashString("rigidbodyspecs"));
        if(!image.Range(reference,8))return true;
        const auto* bodyCollection=image.Find(image.Word(reference),image.Word(reference+4));
        if(!bodyCollection || !image.Range(bodyCollection->base,0x101))return true;
        const auto& rootRecord=bounds.records[selected];
        auto next=std::make_unique<NativeSceneryPhysicsBody>();
        const auto model=models.find(placement.sceneryRecord);
        next->sequenceOwner=part==~0u && model!=models.end()?
            model->second.sequenceOwner:nextSequenceOwner++;
        next->collectionKey=placement.collectionKey;
        next->boundsKey=placement.boundsKey;next->boundsEntry=selected;
        next->sceneryRecord=placement.sceneryRecord;
        // 677540 builds the spawned part under this authored scenery model;
        // 6722C0/6FC5F0 therefore initialize its ownerMissing byte to zero.
        next->sourceModelParent=part==~0u&&!explicitWake?~0u:placement.sceneryRecord;
        next->noCarEffect=attributes.Flag(*collection,0x1f989f01u);
        // DamageVehicle69C030 binds this smackable and reads base+1C.
        // This is independent of NO_CAR_EFFECT in the physical response.
        if(!image.Range(collection->base,0x1d)){error="truncated smackable damage policy";return false;}
        next->noCarDamage=image.bytes[collection->base+0x1c]!=0;
        next->cost=std::bit_cast<int>(attributes.Number(*collection,0x6db7d192u));
        std::copy_n(image.bytes.data()+bodyCollection->base,0x101,next->policy.begin());
        next->surfaceKey=Word(next->policy.data()+0xa8);
        auto& body=next->body;
        auto& physical=next->physical;
        body.state=&next->current;
        body.collisionPolicy=reinterpret_cast<BodyCollisionPolicy*>(next->policy.data());
        physical.mass=mass;
        body.kind=2;
        body.worldDimensions[1]=1;
        body.geometryList.next=body.geometryList.previous=&body.geometryList;
        body.ownedList.next=body.ownedList.previous=&body.ownedList;
        const auto* root=rootRecord.data();
        float center[3],geometryExtents[3];
        auto* inertia=reinterpret_cast<float*>(physical.referenceVector);
        math::WithPrecision([&]<class Real>() {
            for(unsigned i=0;i<3;++i) {
                const float extent=Real(Short(root+0x10+i*2))*.001f;
                geometryExtents[i]=extent;
                body.extents[i]=extent>.025f?extent:.025f;
                center[i]=Real(Short(root+0x18+i*2))*.001f;
            }
            physical.inverseMass=Real(1)/mass;
            // MeasureBox6888DA..688A6C: square the full box edges, round
            // each 1/12 sum, multiply by mass, then double the stored tensor.
            const Real x=Real(body.extents[0])*2;
            const Real y=Real(body.extents[1])*2;
            const Real z=Real(body.extents[2])*2;
            const float xx=x*x;
            const float first=(z*z+y*y)*0.0833333358f;
            const float second=(y*y+xx)*0.0833333358f;
            const float third=(z*z+xx)*0.0833333358f;
            inertia[0]=Real(first)*mass;
            inertia[1]=Real(third)*mass;
            inertia[2]=Real(second)*mass;
            for(unsigned i=0;i<3;++i)inertia[i]=Real(inertia[i])*2;
        });
        const auto scale=attributes.Value(*collection,0xfb19212fu);
        if(image.Range(scale,12))math::WithPrecision([&]<class Real>() {
            for(unsigned i=0;i<3;++i) {
                const float factor=std::bit_cast<float>(image.Word(scale+i*4));
                if(factor>0)inertia[i]=Real(inertia[i])*factor;
            }
        });
        math::QuaternionToAffine(placement.orientation.data(),next->initial.data());
        std::copy_n(placement.position.data(),3,next->initial.begin()+12);
        math::TransformPoint(center,next->initial.data(),physical.position);
        std::copy_n(physical.position,3,next->initial.begin()+12);
        body.Motion().SetOrientation(next->initial.data());
        next->inverseInitial=InverseRigid(next->initial);
        std::copy_n(reinterpret_cast<const float*>(next->policy.data()+0x90),3,body.pivotOffset);
        next->InitializeInterfaces();
        // 684DF0 binds the authored attachment level through 697020 on a
        // scenery root. Spawned fragments enter the active dynamics model.
        physical.modelingState=part==~0u?1:0;
        const float attachmentLevel=Float(image.bytes.data()+collection->base+0x18);
        if(part==~0u && attachmentLevel!=0.f) {
            physical.collisionFlags|=2u;
            body.collisionPublicationValue=attachmentLevel>0.f?attachmentLevel:0.f;
        }
        physical.participationFlags=2;
        if(Float(next->policy.data()+0x10)!=0)physical.collisionFlags|=0x20;
        if(Float(next->policy.data()+0x60)!=0)physical.participationFlags|=8;
        bool hasPointCloud=false;
        const auto offer=[&](const unsigned char* node,bool expanded) {
            const auto flags=static_cast<unsigned short>(Short(node+0x0e));
            if(expanded && (flags&0x20u))return;
            if(flags&0x10u)hasPointCloud=true;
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
                    dimensions[i]=Real(Short(node+0x10+i*2))*.001f;
                    offset[i]=expanded?float(Real(Short(node+8+i*2))*.001f):0.f;
                }
                for(unsigned i=0;i<4;++i) {
                    const float component=expanded?float(Real(Short(node+i*2))*.00003051851f):float(i==3);
                    orientation[i]=std::bit_cast<unsigned>(component);
                }
                if(kind==1)for(unsigned i=0;i<3;++i)
                    dimensions[i]=Real(dimensions[i])+Float(next->policy.data()+i*4);
            });
            if(kind==2) {
                std::fill_n(dimensions,3,Float(node+0x20));
                std::fill_n(orientation,3,0u);
                orientation[3]=0x3f800000u;
                mask|=0x10u;
            }
            NativeSceneryPhysicsBody::Shape shape;
            const unsigned surface[2]{},context[1]{Word(node+0x28)};
            shape.primitive.Initialize({dimensions,offset,surface,kind,orientation,mask,context});
            shape.surfaceKey=Word(node+0x24);
            if(!shape.surfaceKey)shape.surfaceKey=next->surfaceKey;
            // AddPrimitive68Bxxx puts spheres at the head and boxes at tail.
            if(kind==2)next->shapes.insert(next->shapes.begin(),shape);
            else next->shapes.push_back(shape);
        };
        // SubmitRun672050 submits the actual children before its root fallback;
        // collector6A6DA0 applies the local frame and the original mask bits.
        const auto* rootNode=rootRecord.data();
        const int first=Short(rootNode+0x1e);
        const unsigned count=rootNode[0x16];
        if(count && first>=0) {
            if(unsigned(first)>bounds.records.size() || count>bounds.records.size()-unsigned(first)) {
                error="scenery compound exceeds authored bounds records";
                return false;
            }
            for(unsigned i=0;i<count;++i)offer(bounds.records[unsigned(first)+i].data(),true);
        }
        if(next->shapes.empty())offer(rootNode,false);
        if(next->shapes.empty()) {
            // A point-cloud-only collection belongs to the separate owned mesh
            // path. It must not be substituted by one enclosing contact box.
            if(hasPointCloud)return true;
            if(Word(next->policy.data()+0xb0) || Word(next->policy.data()+0xb4))return true;
            const unsigned surface[2]{},quaternion[4]{0,0,0,0x3f800000};
            const unsigned context[1]{part==~0u?0u:Word(rootNode+0x28)};
            const float offset[3]{};
            float dimensions[3];
            for(unsigned i=0;i<3;++i)
                dimensions[i]=(selected?geometryExtents[i]:body.extents[i])+Float(next->policy.data()+i*4);
            next->primitive.Initialize({dimensions,offset,surface,1,quaternion,7,context});
        }
        next->LinkPrimitives();
        const auto old=bodies.find(BodyKey(placement.sceneryRecord,part));
        if(old!=bodies.end() && (model==models.end() ||
           old->second->sequenceOwner!=model->second.sequenceOwner))
            sequences.Forget(old->second->sequenceOwner);
        if(old!=bodies.end())bodyIdentities.erase(reinterpret_cast<std::uintptr_t>(&old->second->body));
        bodyIdentities.emplace(reinterpret_cast<std::uintptr_t>(&next->body),next.get());
        bodies.insert_or_assign(BodyKey(placement.sceneryRecord,part),std::move(next));
        error.clear();
        return true;
    }
};
NativeSceneryPhysics::NativeSceneryPhysics():state_(std::make_unique<State>()) {}
NativeSceneryPhysics::~NativeSceneryPhysics()=default;
bool NativeSceneryPhysics::SpawnRoadblockProp(const render::NativeTrackArchive& archive,
        unsigned record,const std::string& resource,unsigned collectionKey,const Matrix& pose,
        bool spikes,std::string& error) {
    if(state_->roadblockProps.contains(record)){error="duplicate roadblock prop identity";return false;}
    const auto* geometry=archive.Find(str::HashUpper(resource.c_str()));
    const auto* bounds=archive.PhysicsBounds(HashString(resource.c_str()));
    if(!geometry||!bounds||bounds->records.empty()){error="missing authored roadblock resource: "+resource;return false;}
    state_->archive=&archive;
    render::NativeTrackPhysicsPlacement placement;
    placement.geometryKey=geometry->key;placement.boundsKey=bounds->key;
    placement.collectionKey=collectionKey;placement.sceneryRecord=record;
    math::MatrixToQuaternion<4u,false>(pose.data(),placement.orientation.data());
    std::copy_n(pose.data()+12,3,placement.position.data());
    State::SceneModel model;
    model.collectionKey=collectionKey;model.placement=placement;model.initial=pose;
    model.sequenceOwner=state_->nextSequenceOwner++;
    auto& instance=model.authored;
    instance.models.fill(geometry->key);instance.transform=Multiply(Multiply(sceneryToSimulation,pose),simulationToScenery);
    instance.flags=0x12;instance.physicsPlacement=record;
    // Bounds are transformed from their real solid, independently of physics padding.
    for(unsigned axis=0;axis<3;++axis) {
        instance.minimum[axis]=std::numeric_limits<float>::max();instance.maximum[axis]=-instance.minimum[axis];
    }
    for(unsigned corner=0;corner<8;++corner) {
        float local[3],point[3];
        for(unsigned axis=0;axis<3;++axis)local[axis]=(corner&(1u<<axis))?geometry->maximum[axis]:geometry->minimum[axis];
        math::TransformPoint(local,instance.transform.data(),point);
        for(unsigned axis=0;axis<3;++axis){instance.minimum[axis]=std::min(instance.minimum[axis],point[axis]);instance.maximum[axis]=std::max(instance.maximum[axis],point[axis]);}
    }
    float squared=0;
    for(unsigned axis=0;axis<3;++axis){instance.centre[axis]=(instance.minimum[axis]+instance.maximum[axis])*.5f;const float half=(instance.maximum[axis]-instance.minimum[axis])*.5f;squared+=half*half;}
    instance.radius=std::sqrt(squared);
    state_->placementRecords.emplace(record,record);
    state_->sequenceModels.emplace(model.sequenceOwner,record);
    state_->modelOrder.push_back(record);state_->models.emplace(record,std::move(model));
    if(!state_->Make(placement,*bounds,error,0,~0u,true))return false;
    const auto found=state_->bodies.find(BodyKey(record));
    if(found==state_->bodies.end()){error="roadblock prop has no authored physical body";return false;}
    found->second->authored=state_->models.at(record).authored;
    state_->Activate(*found->second);
    state_->roadblockProps.emplace(record,spikes);
    error.clear();return true;
}
void NativeSceneryPhysics::RemoveRoadblockProps(std::span<const unsigned> identities) {
    for(unsigned record:identities) {
        if(!state_->roadblockProps.erase(record))continue;
        if(const auto found=state_->models.find(record);found!=state_->models.end()){
            state_->sequences.Forget(found->second.sequenceOwner);
            state_->sequenceModels.erase(found->second.sequenceOwner);state_->models.erase(found);
        }
        for(auto it=state_->bodies.begin();it!=state_->bodies.end();) {
            if(it->second->sceneryRecord!=record){++it;continue;}
            state_->bodyIdentities.erase(reinterpret_cast<std::uintptr_t>(&it->second->body));it=state_->bodies.erase(it);
        }
        std::erase(state_->modelOrder,record);state_->placementRecords.erase(record);
    }
}
std::vector<render::NativeTrackInstance> NativeSceneryPhysics::RoadblockProps()const {
    std::vector<render::NativeTrackInstance> result;
    for(const auto& [record,spikes]:state_->roadblockProps) {
        result.push_back(state_->models.at(record).authored);Apply(result.back());
    }
    return result;
}
std::span<const unsigned> NativeSceneryPhysics::SpikeHits()const{return state_->spikeHits;}
bool NativeSceneryPhysics::Load(const std::filesystem::path& root,std::string& error) {
    state_=std::make_unique<State>();
    return state_->attributes.image.Load(root/"GLOBAL/attributes.bin","db",error)&&state_->sequences.Init(root,error);
}
bool NativeSceneryPhysics::Restore(const render::NativeTrackArchive& archive,std::string& error,unsigned placementMask) {
    // World_RestoreProps74D320 removes live fragments and restores the authored
    // model owners. Keep the resident attributes and sequence resources.
    auto& s=*state_;
    for(std::uintptr_t owner=1;owner<s.nextSequenceOwner;++owner)s.sequences.Forget(owner);
    s.bodies.clear();s.bodyIdentities.clear();s.nextActivationOrder=0;
    s.partMarks.clear();s.fragmented.clear();s.contacts.clear();s.breakerZones.clear();
    s.playerIdentity=0;s.vehicleCauses.clear();s.lastGameplayMoment=0;
    s.momentStreams.clear();s.raceNisEvents.clear();s.explosions.clear();s.visualEffects.clear();
    s.placementRecords.clear();s.processed.clear();s.roadblockProps.clear();s.spikeHits.clear();
    s.models.clear();s.sequenceModels.clear();s.modelOrder.clear();s.nextSequenceOwner=1;
    return Sync(archive,error,placementMask);
}
bool NativeSceneryPhysics::Sync(const render::NativeTrackArchive& archive,std::string& error,unsigned placementMask) {
    state_->archive=&archive;
    for(const auto& instance:archive.Instances()) {
        if(instance.physicsPlacement==~0u||instance.physicsPart!=~0u)continue;
        const auto& placement=archive.PhysicsPlacements()[instance.physicsPlacement];
        // Handle6829D0 -> Refresh681620 skips model creation and hides its scenery entry.
        if(placement.flags & placementMask){
            state_->placementRecords[instance.physicsPlacement]=~0u;
            continue;
        }
        state_->placementRecords[instance.physicsPlacement]=placement.sceneryRecord;
        // Reset6778F0/ModelObject6E9F20 registers the real scene source before
        // any Smackable exists. A disabled automatic trigger may still be woken.
        if(!state_->models.contains(placement.sceneryRecord)) {
            State::SceneModel model;
            model.authored=instance;
            model.collectionKey=placement.collectionKey;model.placement=placement;
            // Matrix66B4A0 -> WorldMatrix66B520: this source landmark uses
            // the descriptor's bound centre, independently of its draw pivot.
            math::QuaternionToAffine(placement.orientation.data(),model.initial.data());
            std::copy_n(placement.position.data(),3,model.initial.begin()+12);
            if(const auto* bounds=archive.PhysicsBounds(placement.boundsKey);bounds && !bounds->records.empty()) {
                const auto* root=bounds->records[0].data();
                const float offset[3]{float(Short(root+0x18))*.001f,
                    float(Short(root+0x1a))*.001f,float(Short(root+0x1c))*.001f};
                float centre[3];math::TransformVector_401670(offset,model.initial.data(),centre);
                math::WithPrecision([&]<class Real>() {
                    model.initial[12]=Real(centre[0])+placement.position[0];
                    model.initial[13]=Real(placement.position[1])+centre[1];
                    model.initial[14]=Real(centre[2])+placement.position[2];
                });
            }
            model.sequenceOwner=state_->nextSequenceOwner++;
            const auto* collection=state_->attributes.image.Find(nfs::HashString("smackable"),placement.collectionKey);
            // Reload677830/Refresh66B080 bind the real per-model tuning key
            // independently of the flags controlling automatic WTrigger entry.
            model.subscribed=collection && state_->attributes.image.Range(collection->base,12) &&
                state_->attributes.image.Word(collection->base+8)!=0;
            state_->sequenceModels.emplace(model.sequenceOwner,placement.sceneryRecord);
            state_->modelOrder.push_back(placement.sceneryRecord);
            state_->models.emplace(placement.sceneryRecord,std::move(model));
        }

        if(!state_->processed.insert(placement.sceneryRecord).second)continue;
        const auto* bounds=archive.PhysicsBounds(placement.boundsKey);
        if(bounds && !state_->Make(placement,*bounds,error))return false;
        state_->partMarks.try_emplace(placement.sceneryRecord,~0u);
        const auto found=state_->bodies.find(BodyKey(placement.sceneryRecord));
        if(found!=state_->bodies.end())found->second->authored=instance;
    }
    return true;
}
bool NativeSceneryPhysics::StepExplosions(float dt,
        std::span<car::NativeDrivingVehicle* const> cars,std::string&) {
    // Sweep66FF10 precedes Advance670030's radius update. The CollisionMap
    // visits whole bodies; individual compound primitives are not substitutes.
    std::vector<NativeSceneryPhysicsBody*> targets;
    for(auto& [key,object]:state_->bodies)
        if(object->active && object->enabled)targets.push_back(object.get());
    std::sort(targets.begin(),targets.end(),[](const auto* a,const auto* b) {
        return a->sequenceOwner<b->sequenceOwner;
    });
    for(auto& explosion:state_->explosions) {
        const float zero[3]{};
        const float radius[3]{explosion.radius,explosion.radius,explosion.radius};
        DynamicsCollisionGeometry sphere;
        DynamicsCollisionGeometry::ConstructEntry(&sphere,std::array<float,16>{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1}.data(),
            explosion.position.data(),radius,2,zero);
        const auto hit=[&](NativeCollisionBody target,float coefficient,bool scenery) {
            return math::WithPrecision([&]<class Real>() {
                const auto round=[](math::Calculation v){return math::RoundCalculation<Real>(v);};
                const auto dx=round(math::Calculation(target.physical.position[0])-explosion.position[0]);
                const auto dy=round(math::Calculation(target.physical.position[1])-explosion.position[1]);
                const auto dz=round(math::Calculation(target.physical.position[2])-explosion.position[2]);
                const float reach=float(round(math::Calculation(target.physical.radius)+explosion.radius));
                const auto distance=round(round(round(dx*dx)+round(dy*dy))+round(dz*dz));
                if(!(round(math::Calculation(reach)*reach)>distance))return false;
                DynamicsCollisionGeometry box;
                DynamicsCollisionGeometry::ConstructEntry(&box,target.physical.basis,
                    target.physical.position,target.body.extents,1,zero);
                if(!DynamicsCollisionGeometry::FindIntersection(&box,&sphere,&box))return false;
                const auto* normal=reinterpret_cast<const float*>(box.unk_80);
                const auto* point=reinterpret_cast<const float*>(box.unk_70);
                float velocity[3];target.body.Motion().GetPointVelocity(point,velocity);
                const float desired=float(round(math::Calculation(explosion.speed)*coefficient));
                const auto product=[&](unsigned i){return round(math::Calculation(velocity[i])*normal[i]);};
                const auto dot=scenery?round(round(product(2)+product(0))+product(1)):
                    round(round(product(0)+product(1))+product(2));
                if(dot<desired) {
                    const auto shortfall=round(math::Calculation(desired)-dot);
                    const auto factor=round(math::Calculation(target.physical.mass)/dt);
                    float force[3];
                    for(unsigned i=0;i<3;++i) {
                        const float along=float(round(shortfall*normal[i]));
                        force[i]=float(round(math::Calculation(along)*factor));
                    }
                    // 677100/676E20 call AddForceAt6977F0. PrepareRecord wakes
                    // and Detach697050 releases the pin, without a pair threshold.
                    target.body.Dynamics().AddForceAt(force,point);
                }
                return true;
            });
        };
        if(explosion.flags&1u)for(auto* object:targets) {
            if(!explosion.includeOwner && object->sequenceOwner==explosion.owner)continue;
            const auto* collection=state_->attributes.image.Find(nfs::HashString("smackable"),object->collectionKey);
            if(!collection)continue;
            const auto value=state_->attributes.Value(*collection,0x360552dau);
            const float coefficient=state_->attributes.image.Range(value,4)?
                std::bit_cast<float>(state_->attributes.image.Word(value)):0.f;
            if(coefficient<=0.f || !hit(object->Contact(),coefficient,true))continue;
            const float now=sim::SimulationClock::ElapsedSeconds();
            object->notices.push_back({0xab556d39u,now});
            if(explosion.secondary)object->notices.push_back({0xffcd8a63u,now});
        }
        // Actual Donut payloads clear bit2. Keep the original car/player gates
        // for authored requests that retain them (676E20).
        if(explosion.flags&2u)for(unsigned i=0;i<cars.size();++i) {
            if(!cars[i] || (i==0 && !(explosion.flags&4u)))continue;
            auto target=cars[i]->ContactBody();
            const float coefficient=math::WithPrecision([&]<class Real>() {
                return float(math::RoundCalculation<Real>(math::Calculation(800.f)/target.physical.mass));
            });
            hit(target,coefficient,false);
        }
    }
    std::erase_if(state_->explosions,[&](auto& explosion) {
        return math::WithPrecision([&]<class Real>() {
            const auto next=math::RoundCalculation<Real>(math::Calculation(explosion.radius)+
                math::RoundCalculation<Real>(math::Calculation(dt)*explosion.speed));
            if(next>explosion.maximum)return true;
            explosion.radius=float(next);return false;
        });
    });
    return true;
}
bool NativeSceneryPhysics::Step(float dt,std::span<car::NativeDrivingVehicle* const> cars,
                              NativeTrackCollision& world,std::string& error) {
    state_->contacts.clear();
    state_->spikeHits.clear();
    state_->breakerZones.clear();
    state_->raceNisEvents.clear();
    state_->momentStreams.clear();
    state_->visualEffects.clear();
    state_->playerIdentity=cars.empty()||!cars[0]?0:cars[0]->CollisionIdentity();
    std::erase_if(state_->vehicleCauses,[&](const auto& entry){
        return std::none_of(cars.begin(),cars.end(),[&](const auto* car){
            return car && car->CollisionIdentity()==entry.first;
        });
    });
    if(!(dt>0) || !world.Scene().defaultSurface)return true;
    // SpikeStrip::Collide6A4C80 sweeps each grounded, intact wheel against
    // the strip's real collision box. Centre proximity cannot burst a tyre.
    for(const auto& [record,spikes]:state_->roadblockProps)if(spikes) {
        const auto found=state_->bodies.find(BodyKey(record));if(found==state_->bodies.end())continue;
        const auto& strip=*found->second;
        DynamicsCollisionGeometry stripBox;
        const auto transform=strip.Transform();
        const float stationary[3]{};
        float stripCentre[3];math::TransformPoint(strip.primitive.offset,transform.data(),stripCentre);
        DynamicsCollisionGeometry::ConstructEntry(&stripBox,transform.data(),
            stripCentre,strip.primitive.dimensions,1,stationary);
        for(auto* vehicle:cars)if(vehicle)for(unsigned wheel=0;wheel<4;++wheel) {
            if(!vehicle->WheelGrounded(wheel)||vehicle->WheelDamage(wheel))continue;
            const auto& state=vehicle->State();
            const float radius=vehicle->WheelRadius(wheel),extents[]{.15f,radius,radius};
            const float motion[]{state.velocity[0]*dt,state.velocity[1]*dt,state.velocity[2]*dt};
            DynamicsCollisionGeometry wheelBox;
            DynamicsCollisionGeometry::ConstructEntry(&wheelBox,state.body.data(),state.wheels[wheel].data()+12,extents,1,motion);
            if(DynamicsCollisionGeometry::FindIntersection(&stripBox,&wheelBox,&wheelBox)&&vehicle->PunctureWheel(wheel)&&vehicle==cars.front())
                if(std::find(state_->spikeHits.begin(),state_->spikeHits.end(),record)==state_->spikeHits.end())state_->spikeHits.push_back(record);
        }
    }
    if(!StepExplosions(dt,cars,error))return false;
    for(auto& [record,entry]:state_->bodies) {
        auto& object=*entry;
        object.impacts.clear();
        object.pairReady=object.enabled && object.active;
        if(!object.enabled)continue;
        if(!object.active) {
            for(auto* vehicle:cars) {
                if(!vehicle || !car::NativeBodiesIntersect(vehicle->ContactBody(),object.Contact()))continue;
                // WTrigger -> ESpawnSmackable -> 63B790 enables the body;
                // the message is retired after this simulation task.
                state_->Activate(object);
                break;
            }
            continue;
        }
        object.Step(dt,world);
        for(unsigned i=0;i<cars.size();++i) {
            if(!cars[i])continue;
            const auto impactBegin=object.impacts.size();
            if(!cars[i]->ResolveContact(object.Contact()))continue;
            state_->ReportVehicleContact(object,impactBegin,cars[i]->CollisionIdentity(),i==0);
        }
    }
    std::vector<NativeSceneryPhysicsBody*> attaching;
    int xCrossings=0,zCrossings=0;
    for(auto& [key,entry]:state_->bodies) {
        auto& object=*entry;
        // RigidBody::CanCollideWithObjects699F30 is shared by RBSmackable:
        // a real geometry context, policy+100 clear, and modeling !=2.
        const bool eligible=object.pairReady && object.body.primitiveCount!=0 &&
            object.policy[0x100]==0 && object.physical.modelingState!=2;
        if(!eligible) {
            if(object.sweepRegistered) {
                object.sweep.Detach();
                object.sweepRegistered=false;
            }
            continue;
        }
        if(!object.sweepRegistered) {
            attaching.push_back(&object);
            continue;
        }
        math::WithPrecision([&]<class Real>() {
            const Real radius=object.body.broadphaseRadius;
            const Real x=object.physical.position[0],z=object.physical.position[2];
            object.sweep.x.minimum.pendingKey=x-radius;
            object.sweep.x.maximum.pendingKey=x+radius;
            object.sweep.z.minimum.pendingKey=z-radius;
            object.sweep.z.maximum.pendingKey=z+radius;
        });
        if(object.sweep.x.minimum.next!=&object.sweep.x.maximum)++xCrossings;
        if(object.sweep.z.minimum.next!=&object.sweep.z.maximum)++zCrossings;
    }
    // Native bodies enter the rigid ring at its tail. Keep the actual factory
    // activation order for new boxes; persistent endpoints retain tie history.
    std::sort(attaching.begin(),attaching.end(),[](const auto* a,const auto* b) {
        return a->activationOrder<b->activationOrder;
    });
    for(auto* object:attaching) {
        object->sweep.Initialize(state_->sweep,object,object->physical.position,object->body.broadphaseRadius);
        object->sweepRegistered=true;
    }
    state_->sweep.Sort();
    state_->sweep.ForEachOverlap(xCrossings<zCrossings,[](void* first,void* second,void* context) {
        auto& a=*static_cast<NativeSceneryPhysicsBody*>(first);
        auto& b=*static_cast<NativeSceneryPhysicsBody*>(second);
        // 66A360 permits kind2 pairs unless both participation bits are set or
        // the bodies share a real articulation. This finite constructor creates
        // no articulated joints; the existing participation predicate is exact.
        if(!BodyCollisionRules::AllowsPair(&a.body,&b.body) ||
           !BodyCollisionRules::AllowsPair(&b.body,&a.body))return;
        const auto begin=a.impacts.size();
        if(ResolveNativeBodyContact(a.Contact(),b.Contact()))
            static_cast<State*>(context)->ReportSceneryContact(a,b,begin);
    },state_.get());
    return DispatchImpacts(cars,error);

}
bool NativeSceneryPhysics::DispatchImpacts(std::span<car::NativeDrivingVehicle* const> cars,std::string& error){
    std::vector<NativeScenerySequences::Event> events;
    if(!state_->sequences.Advance(sim::SimulationClock::ElapsedSeconds(),events,error))return false;
    for(const auto& [key,entry]:state_->bodies){
        auto& object=*entry;
        const auto detach=[&](const car::WorldCollisionEvent& event,bool first){
            if(!(event.flags&(first?0x10u:0x40u)))return true;
            std::vector<NativeScenerySequences::Event> messages;
            if(!state_->sequences.OnDetach(object.sequenceOwner,object.collectionKey,
                    sim::SimulationClock::ElapsedSeconds(),messages,error))return false;
            events.insert(events.end(),messages.begin(),messages.end());
            return true;
        };
        for(const auto& notice:object.notices) {
            if(!state_->sequences.OnStimulus(object.sequenceOwner,object.collectionKey,notice.key,
                    notice.time,events,error))return false;
        }
        object.notices.clear();
        for(const auto& event:object.impacts){
            const auto length=math::LengthOf_410180(event.normalVelocity.values);
            const float speed=math::StoreCalculation32(length);
            const auto self=reinterpret_cast<std::uintptr_t>(&object.body);
            const bool first=event.firstIdentity==self;
            if(!first&&event.secondIdentity!=self)continue;
            // 697050 runs after pair publication even if TakeImpact's speed
            // gate declines the event. Only the published release bit allows it.
            if(length<1.f){if(!detach(event,first))return false;continue;}
            const auto subject=first?event.secondIdentity:event.firstIdentity;
            int subjectIndex=-1;unsigned subjectKind=0;
            for(unsigned i=0;i<cars.size();++i)if(cars[i]){
                const auto body=cars[i]->ContactBody();
                if(subject==reinterpret_cast<std::uintptr_t>(&body.body)){subjectIndex=int(i);subjectKind=body.body.kind;break;}
            }
            const auto scenerySubject=state_->bodyIdentities.find(subject);
            const bool hasSubject=subjectIndex>=0 || scenerySubject!=state_->bodyIdentities.end();
            if(scenerySubject!=state_->bodyIdentities.end())subjectKind=scenerySubject->second->body.kind;
            const int kind=static_cast<int>(event.flags<<29)>>29;
            const float impact=first?event.firstImpact:event.secondImpact;
            const float strength=math::WithPrecision([&]<class Real>(){return math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(impact)*.022369863f));});
            const auto publish=[&](unsigned system,float value){
                std::vector<NativeScenerySequences::Event> messages;
                const float level=value<1.f?(value<0.f?0.f:value):1.f;
                if(!state_->sequences.OnImpact(object.sequenceOwner,object.collectionKey,system,level,
                    sim::SimulationClock::ElapsedSeconds(),messages,error))return false;
                events.insert(events.end(),messages.begin(),messages.end());
                return true;
            };
            if(kind==1&&hasSubject){
                if(!publish(0xd59062c8u,strength))return false;
                if(subjectIndex==0&&!publish(0x2f698829u,strength))return false;
                if(subjectKind==1&&!publish(0x80b88c1du,strength))return false;
            }else if(kind==2){if(!publish(0x7ebe81c0u,speed*.022369863f))return false;}
            else if(kind==3){if(!publish(0x2bf74e61u,speed*.1f))return false;}
            if(!detach(event,first))return false;
        }
    }
    return DispatchSequenceEvents(events,error);
}
bool NativeSceneryPhysics::DispatchSequenceEvents(std::vector<NativeScenerySequences::Event>& events,
                                                 std::string& error) {
    // EventArena retirement preserves MakeEvent order. An area event appends
    // targeted notices; their resulting events retire after those already held.
    for(std::size_t index=0;index<events.size();++index) {
        const auto event=events[index];
        const auto source=state_->sequenceModels.find(event.owner);
        unsigned record=~0u;
        Matrix sourceMatrix{};
        if(source!=state_->sequenceModels.end()) {
            record=source->second;
            sourceMatrix=state_->ModelTransform(record);
        } else {
            for(const auto& [key,body]:state_->bodies)if(body->sequenceOwner==event.owner) {
                record=body->sceneryRecord;
                sourceMatrix=body->Transform();
                break;
            }
        }
        if(record==~0u)continue; // The real source owner has already retired.
        switch(event.words[0]) {
        case 0xc1af4fddu: {
            // EPlayObjectEffect63AA10: the event names an effect and a real
            // bound marker. A missing marker refuses the request.
            if(event.text[0].empty())break;
            NativeSceneryVisualEffect effect;
            effect.owner=event.owner;effect.sceneryRecord=record;
            effect.time=event.time;effect.name=event.text[0];
            effect.strength=std::clamp(std::bit_cast<float>(event.words[3]),0.f,1.f);
            effect.target=event.words[4];
            effect.local=effect.target && event.words[5];
            std::copy_n(sourceMatrix.data()+12,3,effect.position.begin());
            effect.heading={0,effect.strength,0};
            if(event.words[2]) {
                const auto* marker=state_->Marker(event.owner,event.words[2]);
                if(!marker)break;
                float q[4],up[3];
                for(unsigned n=0;n<4;++n)q[n]=float(Short(marker+n*2))*.00003051851f;
                math::QuaternionAxisY(q,up);
                const float offset[3]{float(Short(marker+8))*.001f,float(Short(marker+10))*.001f,float(Short(marker+12))*.001f};
                math::TransformPoint(offset,sourceMatrix.data(),effect.position.data());
                math::TransformVector_401670(up,sourceMatrix.data(),effect.heading.data());
                for(float& component:effect.heading)component*=effect.strength;
            }
            if(effect.local) {
                auto inverse=sourceMatrix;
                math::InvertRigidTransformInPlace(inverse.data());
                const auto position=effect.position,heading=effect.heading;
                math::TransformPoint(position.data(),inverse.data(),effect.position.data());
                math::TransformVector_401670(heading.data(),inverse.data(),effect.heading.data());
            }
            state_->visualEffects.push_back(std::move(effect));
            break;
        }
        case 0x3338efb8u: // StopObjectEffect63B9E0.
        case 0xc7389f39u: { // StopObjectEffects63BA70.
            const bool all=event.words[0]==0xc7389f39u;
            if(all || event.words[1]) {
                auto& stop=state_->visualEffects.emplace_back();
                stop.owner=event.owner;stop.target=all?0:event.words[1];stop.stop=true;
            }
            break;
        }
        case 0x31bbbae2u: {
            State::Explosion explosion;explosion.owner=event.owner;
            explosion.speed=std::bit_cast<float>(event.words[2]);
            explosion.maximum=std::bit_cast<float>(event.words[3]);
            const float initial=std::bit_cast<float>(event.words[4]);
            // CompleteExplosionEvent63B120 validates the authored radius/speed ratio.
            const bool accepted=math::WithPrecision([&]<class Real>() {
                if(explosion.maximum<=0 || explosion.speed<=0)return false;
                const auto ratio=math::RoundCalculation<Real>(math::Calculation(explosion.maximum)/explosion.speed);
                const float stored=static_cast<float>(ratio);
                const Real step=sim::SimulationClock::StepSeconds();
                return !(ratio>30 || math::RoundCalculation<Real>(math::Calculation(step)+step)>stored || initial>=explosion.maximum);
            });
            if(!accepted)break;
            explosion.radius=initial>.01f?initial:.01f; // Explosion ctor6872D0 ClampScale.
            explosion.includeOwner=event.words[5]!=0;explosion.secondary=event.words[6]!=0;
            explosion.flags=event.words[7]?7u:3u;
            if(event.words[8])explosion.flags&=~2u;
            if(event.words[9])explosion.flags&=~1u;
            std::copy_n(sourceMatrix.data()+12,3,explosion.position.begin());
            if(event.words[1]) {
                const auto* marker=state_->Marker(event.owner,event.words[1]);
                if(!marker)break;
                const float offset[3]{float(Short(marker+8))*.001f,float(Short(marker+10))*.001f,float(Short(marker+12))*.001f};
                math::TransformPoint(offset,sourceMatrix.data(),explosion.position.data());
            }
            state_->explosions.push_back(explosion);
            break;
        }
        case 0xf07a31acu: {
            // 62D8A0 publishes EventScratch's actual source matrix translation.
            NativeSceneryMomentStream request;
            request.sourceOwner=event.owner;
            request.sceneryRecord=record;
            std::copy_n(sourceMatrix.data()+12,3,request.position.begin());
            request.name=event.text[0];
            state_->momentStreams.push_back(std::move(request));
            break;
        }
        case 0x66666dc8u:
            state_->raceNisEvents.push_back({event.owner,record,event.words[1],event.words[4],event.words[5],
                event.text[0],event.text[1],event.text[2],event.text[3]});
            break;
        case 0x7df7f613u: {

            // ETriggerMomentNIS632080 captures this source model's identity.
            // 63BE40 resolves its current causal Simable and tests IsPlayer24;
            // Area does not grant its receiving model the sender's causality.
            SceneryCausality cause;
            if(source!=state_->sequenceModels.end())cause=state_->models.at(record).causality;
            else for(const auto& [key,body]:state_->bodies)
                if(body->sequenceOwner==event.owner){cause=body->causality;break;}
            if(cause.vehicle!=0 && cause.vehicle==state_->playerIdentity)
                state_->lastGameplayMoment=sim::SimulationClock::ElapsedSeconds();
            break;
        }
        case 0xdda7829bu: {
            // 62AF90/620DF0 capture EventScratch's real source transform. The
            // receiver 439E60 starts the duration at message retirement.
            NativeSceneryBreakerZone zone;
            zone.sceneryRecord=record;
            zone.sourceOwner=event.owner;
            std::copy_n(sourceMatrix.data()+12,3,zone.centre.begin());
            zone.radius=std::bit_cast<float>(event.words[1]);
            zone.duration=std::bit_cast<float>(event.words[2]);
            state_->breakerZones.push_back(zone);
            break;
        }
        case 0x2554c48au:
            if(!SpawnSequenceFragment(*state_->archive,record,event.owner,event.words,error))return false;
            break;
        case 0x762442f3u: {
            const auto system=event.words[1],stimulus=event.words[2];
            const float radius=std::bit_cast<float>(event.words[4]);
            const float reach=math::WithPrecision([&]<class Real>() {
                return math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(radius)*radius));
            });
            for(const unsigned target:state_->modelOrder) {
                const auto& object=state_->models.at(target);
                if(!object.subscribed || !state_->sequences.HasSystem(object.collectionKey,system))continue;
                const auto transform=state_->ModelTransform(target);
                const bool within=math::WithPrecision([&]<class Real>() {
                    const auto round=[](math::Calculation value){return math::RoundCalculation<Real>(value);};
                    const auto dy=round(math::Calculation(transform[13])-sourceMatrix[13]);
                    const auto dx=round(math::Calculation(transform[12])-sourceMatrix[12]);
                    const auto dz=round(math::Calculation(transform[14])-sourceMatrix[14]);
                    // ProcessAreaStimulus63AD00: z, x, y; strict radius test.
                    return round(round(round(dz*dz)+round(dx*dx))+round(dy*dy))<reach;
                });
                if(within && !state_->sequences.Offer(object.sequenceOwner,object.collectionKey,
                        system,stimulus,event.time,events,error))return false;
            }
            break;
        }
        case 0x8e60a642u: {
            if(source==state_->sequenceModels.end())break;
            auto found=state_->bodies.find(BodyKey(record));
            if(found!=state_->bodies.end() && (found->second->active || !found->second->enabled))break;
            auto& model=state_->models.at(record);
            const auto& placement=model.placement;
            const auto* bounds=state_->archive->PhysicsBounds(placement.boundsKey);
            if(!bounds)break;
            // EWakeObject63C210 -> SceneryModel.slot10/66B600 explicitly fires
            // the real trigger even when its normal WTrigger100 bit was cleared.
            if(found==state_->bodies.end() && !state_->Make(placement,*bounds,error,0,~0u,true))return false;
            found=state_->bodies.find(BodyKey(record));
            if(found!=state_->bodies.end()) {
                found->second->authored=model.authored;
                state_->Activate(*found->second);
                found->second->sourceModelParent=record;
            }
            break;
        }
        case 0x0713d2fau:
            // Hide638A50 addresses the original source model, not every mesh
            // sharing its geometry. Its detached physical render is separate.
            if(source!=state_->sequenceModels.end())state_->models.at(record).hidden=true;
            break;
        }
    }
    error.clear();
    return true;
}
bool NativeSceneryPhysics::SpawnFragment(const render::NativeTrackArchive& archive,unsigned record,
        std::span<const unsigned,12> payload,std::string& error){
    return SpawnSequenceFragment(archive,record,0,payload,error);
}
bool NativeSceneryPhysics::SpawnSequenceFragment(const render::NativeTrackArchive& archive,unsigned record,
        std::uintptr_t sourceOwner,std::span<const unsigned,12> payload,std::string& error){
    NativeSceneryPhysicsBody* sourceBody=nullptr;
    std::uint64_t sourceKey=BodyKey(record);
    for(const auto& [key,body]:state_->bodies) {
        if(body->sceneryRecord!=record)continue;
        if((sourceOwner && body->sequenceOwner==sourceOwner) || (!sourceOwner && key==sourceKey)) {
            sourceBody=body.get();
            sourceKey=key;
            break;
        }
    }
    const auto model=state_->models.find(record);
    if(model==state_->models.end())return true;
    // ESpawnFragment631A50 captures the real model even when that static
    // source has no primary physical body yet.
    const auto instance=sourceBody?sourceBody->authored:model->second.authored;
    Matrix delta{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    if(sourceBody)delta=Multiply(sourceBody->inverseInitial,sourceBody->Transform());

    const auto& placement=model->second.placement;
    const auto parts=archive.SceneryParts(placement.partsKey);
    if(parts.empty())return true;
    const auto& group=parts[0];unsigned part=~0u;
    for(unsigned i=0;i<group.childCount;++i){const unsigned index=group.firstChild+i;
        if(index<parts.size()&&parts[index].key==payload[1]){part=index;break;}
    }
    if(part==~0u)return true;
    const unsigned mask=1u<<(part&31);
    //63B320 slot70 requires the source mark; slot4C refuses an existing child.
    if(payload[9]==0&&!(state_->partMarks[record]&mask))return true;
    if(payload[5]==0&&state_->bodies.contains(BodyKey(record,part)))return true;
    const auto* bounds=archive.PhysicsBounds(placement.boundsKey);
    if(!bounds||bounds->records.empty())return true;
    const unsigned descriptorIndex=sourceBody?sourceBody->boundsEntry:0u;
    if(descriptorIndex>=bounds->records.size())return true;
    const auto* descriptor=bounds->records[descriptorIndex].data();const int first=Short(descriptor+0x1e);
    const unsigned count=descriptor[0x16];unsigned selected=~0u;
    if(first>=0&&unsigned(first)<=bounds->records.size()&&count<=bounds->records.size()-unsigned(first))
        for(unsigned i=0;i<count;++i)if(Word(bounds->records[unsigned(first)+i].data()+0x28)==payload[2]){selected=unsigned(first)+i;break;}
    //677540 declines a missing named bounds entry or collection.63B320's
    // visual-only event branch does not allocate a physical smackable.
    if(selected==~0u||!payload[3]||payload[10])return true;
    auto partPlacement=placement;partPlacement.collectionKey=payload[3];
    const auto prior=state_->bodies.find(BodyKey(record,part));
    const auto* previous=prior==state_->bodies.end()?nullptr:prior->second.get();
    if(!state_->Make(partPlacement,*bounds,error,selected,part))return false;
    const auto made=state_->bodies.find(BodyKey(record,part));
    if(made==state_->bodies.end()||made->second.get()==previous)return true;
    auto& object=*made->second;object.authored=instance;state_->Activate(object);
    if(sourceOwner) {
        const auto sourceModel=state_->sequenceModels.find(sourceOwner);
        if(sourceModel!=state_->sequenceModels.end())
            object.causality=state_->models.at(sourceModel->second).causality;
        else for(const auto& [key,body]:state_->bodies)
            if(body->sequenceOwner==sourceOwner){object.causality=body->causality;break;}
    }
    object.initial=Multiply(object.initial,delta);
    std::copy_n(object.initial.data()+12,3,object.physical.position);
    object.body.Motion().SetOrientation(object.initial.data());
    object.RefreshPrimitiveCenters();
    if(payload[8])state_->partMarks[record]&=~mask;
    if(payload[7]) {
        const auto source=state_->bodies.find(sourceKey);
        if(source!=state_->bodies.end()){source->second->active=false;source->second->enabled=false;}
        else if(model!=state_->models.end())model->second.hidden=true;
    }
    state_->fragmented.insert(record);
    error.clear();return true;
}
void NativeSceneryPhysics::Apply(render::NativeTrackInstance& instance) const {
    if(instance.physicsPlacement==~0u)return;
    const auto record=state_->placementRecords.find(instance.physicsPlacement);
    if(record==state_->placementRecords.end())return;
    if(record->second==~0u){
        instance.physicsVisible=false;
        return;
    }
    const bool fragmented=state_->fragmented.contains(record->second);
    const auto source=state_->models.find(record->second);
    if(instance.physicsPart==~0u && source!=state_->models.end() && source->second.hidden) {
        const auto detached=state_->bodies.find(BodyKey(record->second));
        if(detached==state_->bodies.end() || !detached->second->active) {
            instance.physicsVisible=false;
            return;
        }
    }

    instance.physicsVisible=instance.physicsPart==~0u?!fragmented:fragmented;
    if(!instance.physicsVisible)return;
    const auto found=state_->bodies.find(BodyKey(record->second,instance.physicsPart));
    if(found==state_->bodies.end() || !found->second->active)return;
    const auto& object=*found->second;
    const auto delta=Multiply(object.inverseInitial,object.Transform());
    const auto world=Multiply(object.authored.transform,sceneryToSimulation);
    instance.transform=Multiply(Multiply(world,delta),simulationToScenery);
    float point[3]{object.authored.centre[0],object.authored.centre[1],object.authored.centre[2]};
    const auto sceneryDelta=Multiply(Multiply(sceneryToSimulation,delta),simulationToScenery);
    math::TransformPoint(point,sceneryDelta.data(),instance.centre.data());
    for(unsigned axis=0;axis<3;++axis) {
        instance.minimum[axis]=instance.centre[axis]-instance.radius;
        instance.maximum[axis]=instance.centre[axis]+instance.radius;
    }
}
bool NativeSceneryPhysics::EffectOwnerTransform(std::uintptr_t owner,Matrix& transform,
                                               std::array<float,3>& velocity) const {
    velocity.fill(0);
    if(const auto model=state_->sequenceModels.find(owner);model!=state_->sequenceModels.end()) {
        transform=state_->ModelTransform(model->second);
        const auto body=state_->bodies.find(BodyKey(model->second));
        if(body!=state_->bodies.end() && body->second->active)
            std::copy_n(body->second->current->linearVelocity,3,velocity.begin());
        return true;
    }
    for(const auto& [key,body]:state_->bodies)if(body->sequenceOwner==owner) {
        transform=body->Transform();
        std::copy_n(body->current->linearVelocity,3,velocity.begin());
        return true;
    }
    return false;
}
std::span<const NativeSceneryVisualEffect> NativeSceneryPhysics::VisualEffects() const {return state_->visualEffects;}
std::span<const NativeSceneryMomentStream> NativeSceneryPhysics::MomentStreams() const {return state_->momentStreams;}
std::span<const NativeSceneryRaceNis> NativeSceneryPhysics::RaceNisEvents() const {return state_->raceNisEvents;}
float NativeSceneryPhysics::LastGameplayMoment() const {return state_->lastGameplayMoment;}
std::span<const NativeSceneryContact> NativeSceneryPhysics::Contacts() const { return state_->contacts; }
std::span<const NativeSceneryBreakerZone> NativeSceneryPhysics::BreakerZones() const { return state_->breakerZones; }
unsigned NativeSceneryPhysics::BodyCount() const { return state_->bodies.size(); }
NativeSceneryBodyCounts NativeSceneryPhysics::BodyCounts() const {
    NativeSceneryBodyCounts result;
    result.total=state_->bodies.size();
    for(const auto& [key,body]:state_->bodies) {
        result.active+=body->active;
        result.enabledActive+=body->active && body->enabled;
    }
    return result;
}
}
