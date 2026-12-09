#include "game/car/physics/rigidbody.h"
#include "game/car/physics/rigidbody_frame.h"
#include "game/car/physics/rigidbody_primitives.h"
#include "game/car/physics/rigidbody_world_collision.h"
#include "game/car/physics/inertia_tensor.h"
#include "game/car/physics/object_collision.h"
#include "game/car/physics/collision_frame_builder.h"
#include "game/car/physics/pair_contact_solver.h"
#include "game/car/physics/body_separation.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include "game/math/precision_arithmetic.h"
#include "game/car/physics/native_collision_body.h"
#include "game/sim/clock.h"

namespace nfs::car {
namespace {
float Float(const void* p) { float value; std::memcpy(&value,p,4);return value; }
// ObjectCollisionResponse698650 selects the responding frame for each side.
// 68A540 returns the live reciprocal of +D0, with zero for nonpositive mass.
float PairImpact(const CollisionFrame& frame,float magnitude) {
    return math::WithPrecision([&]<class Real>() {
        const auto inverse=frame.velocityScale.value>0
            ?math::RoundCalculation<Real>(math::Calculation(1)/frame.velocityScale.value)
            :math::Calculation(0);
        return float(math::RoundCalculation<Real>(inverse*magnitude));
    });
}

bool ResolvePrimitiveContact(NativeCollisionBody self,NativeCollisionBody other,
                             RigidBodyPrimitive& selfPrimitive,RigidBodyPrimitive& otherPrimitive,
                             ObjectCollisionGeometry& geometry) {
    // ObjectCollisionResponse698650 calls both bodies even when the first refuses.
    const float now=sim::SimulationClock::ElapsedSeconds();
    const bool firstAgrees=!self.penetration||self.penetration->Penetrate(now);
    const bool secondAgrees=!other.penetration||other.penetration->Penetrate(now);
    if(!firstAgrees||!secondAgrees)return false;
    CollisionFrame first{},second{};
    CollisionFrameBuilder(first).FromSource(&self.body.articulationSecondaryTable);
    CollisionFrameBuilder(second).FromSource(&other.body.articulationSecondaryTable);
    self.physical.collisionFlags|=8;other.physical.collisionFlags|=8;
    WorldContact contact{};
    float firstFactor=std::sqrt(*self.services.Coefficient(self.body,0xc0,0)*
        *other.services.Coefficient(other.body,0xc0,0));
    float secondFactor=std::sqrt(*self.services.Coefficient(self.body,0xc0,1)*
        *other.services.Coefficient(other.body,0xc0,1));
    contact.constraints={std::min(firstFactor,secondFactor),firstFactor};
    contact.normal=geometry.normal;contact.point=geometry.point;
    const auto responseWeight=[&](NativeCollisionBody owner) {
        float terms[3]{};
        for(unsigned row=0;row<3;++row) {
            float projected=0;for(unsigned j=0;j<3;++j) projected+=contact.normal.values[j]*owner.physical.basis[row*4+j];
            terms[row]=projected*Float(owner.policy.data()+0x50+4*row);
        }
        return std::sqrt(terms[0]*terms[0]+terms[2]*terms[2]+terms[1]*terms[1]);
    };
    first.responseWeight=responseWeight(self);second.responseWeight=responseWeight(other);
    const auto modify=[](NativeCollisionBody vehicle,NativeCollisionBody peer,CollisionFrame& frame) {
        vehicle.body.PublishCollisionState(&peer.body,frame);
        // RBVehicle::ModifyCollision69ABF0: an active override changes
        // pair-response mass and inertia, without changing driving mass.
        if(vehicle.collisionMass>1.e-6f&&!frame.sourceStatus) {
            math::WithPrecision([&]<class Real>() {
                const Real inverse=frame.velocityScale.value>0?Real(1)/frame.velocityScale.value:Real(0);
                const Real scale=inverse*vehicle.collisionMass;
                float inertia[3];
                for(unsigned i=0;i<3;++i)inertia[i]=Real(frame.inertiaScale[i])*scale;
                frame.SetInertiaScale(inertia);frame.SetMass(vehicle.collisionMass);
            });
        }
        // RBVehicle::ModifyCollision 69ABF0 asks a movable smackable for
        // NO_CAR_EFFECT (696180) before separation and the impulse solve.
        if(vehicle.body.kind==1 && peer.body.kind==2 && peer.noCarEffect && !peer.body.IsImmobile()) {
            frame.sourceStatus=1;
            frame.unknowncc=0;
        }
    };
    modify(self,other,first);
    modify(other,self,second);
    if(first.sourceStatus && second.sourceStatus) {
        if(std::bit_cast<float>(first.unknowncc)>0) {first.sourceStatus=0;first.unknowncc=0;}
        if(std::bit_cast<float>(second.unknowncc)>0) {second.sourceStatus=0;second.unknowncc=0;}
    }
    if(!BodySeparation(self.body).Apply(first.sourceStatus,other.body,second.sourceStatus,
        contact.normal.values,contact.point.values,-geometry.depth,geometry.edgeMarker!=0)) return false;
    std::memcpy(first.worldOrigin,self.physical.position,12);std::memcpy(second.worldOrigin,other.physical.position,12);
    if(!PairContactSolver(first).Resolve(second,contact,32)) return false;
    WorldCollisionEvent event{};
    event.point=geometry.point;event.normal=geometry.normal;event.flags=1;
    // ObjectCollisionResponse::Respond records the fixed side before notifying
    // the perpetrator. A contact against a pinned prop can still release parts.
    if(first.sourceStatus)event.flags|=8u;
    if(second.sourceStatus)event.flags|=0x20u;
    if(first.limitKind==2 || second.limitKind==2)event.flags|=0x80u;
    event.firstSurface=reinterpret_cast<const void*>(selfPrimitive.surfaceCollection);
    event.secondSurface=reinterpret_cast<const void*>(otherPrimitive.surfaceCollection);
    event.firstIdentity=reinterpret_cast<std::uintptr_t>(&self.body);
    event.secondIdentity=reinterpret_cast<std::uintptr_t>(&other.body);
    // Respond698xxx publishes each contact relative to its own body's origin,
    // then rotates it through the motion interface before damage classifies it.
    for(unsigned i=0;i<3;++i) {
        event.firstOffset.values[i]=event.point.values[i]-self.physical.position[i];
        event.secondOffset.values[i]=event.point.values[i]-other.physical.position[i];
    }
    self.services.ReportOffset(self.body,event.firstOffset.values);
    other.services.ReportOffset(other.body,event.secondOffset.values);
    std::memcpy(event.firstVelocity.values,self.physical.linearVelocity,12);
    std::memcpy(event.secondVelocity.values,other.physical.linearVelocity,12);
    std::memcpy(event.normalVelocity.values,first.normalVelocity,12);
    std::memcpy(event.tangentVelocity.values,first.tangentVelocity,12);
    for(unsigned i=0;i<3;++i) event.magnitude+=first.normalImpulse[i]*first.normalImpulse[i];
    event.magnitude=std::sqrt(event.magnitude);
    // 698xxx stores the impulse per responding mass before event publication.
    event.firstImpact=PairImpact(first.sourceStatus?second:first,event.magnitude);
    event.secondImpact=PairImpact(second.sourceStatus?first:second,event.magnitude);
    const auto copyBack=[](NativeCollisionBody owner,const CollisionFrame& frame) {
        if(frame.sourceStatus) return;
        std::memcpy(owner.physical.linearVelocity,frame.linearVelocity.values,12);
        std::memcpy(owner.physical.angularRate,frame.angularVelocity.values,12);
        owner.physical.collisionFlags|=0x40;owner.physical.modelingState=0;
    };
    copyBack(self,first);copyBack(other,second);
    // 698650 records release before publication, then 697050 clears the
    // attachment after both receivers have consumed the original pair flags.
    const bool releaseFirst=!first.sourceStatus && (self.physical.collisionFlags&2u);
    const bool releaseSecond=!second.sourceStatus && (other.physical.collisionFlags&2u);
    if(releaseFirst)event.flags|=0x10u;
    if(releaseSecond)event.flags|=0x40u;
    self.services.Publish(event);other.services.Publish(event);
    if(releaseFirst)self.physical.collisionFlags&=0xfdu;
    if(releaseSecond)other.physical.collisionFlags&=0xfdu;
    return true;
}
bool WithinPrimitiveReach(NativeCollisionBody first,NativeCollisionBody second) {
    const float reach=first.body.broadphaseRadius+second.body.broadphaseRadius;
    float square=0;
    for(unsigned i=0;i<3;++i) {
        const float delta=first.physical.position[i]-second.physical.position[i];
        square+=delta*delta;
    }
    return square<=std::max(1.f,reach*reach);
}
bool ObjectPrimitive(const RigidBodyPrimitive& primitive) {
    return (primitive.flags&2u)!=0 && (primitive.flags&8u)==0;
}
} // namespace
bool ResolveNativeBodyContact(NativeCollisionBody self,NativeCollisionBody other) {
    // 6998C0 visits both authored rings, in order. Only object-contact
    // primitives participate; the suspension/world spheres have no bit 2.
    if(!WithinPrimitiveReach(self,other))return false;
    if(self.body.IsImmobile() && other.body.IsImmobile())return false;
    auto* firstEnd=reinterpret_cast<RigidBodyPrimitive*>(&self.body.geometryList);
    auto* secondEnd=reinterpret_cast<RigidBodyPrimitive*>(&other.body.geometryList);
    DynamicsCollisionGeometry first{},second{};
    DynamicsCollisionGeometry::ResetEntry(&first);
    DynamicsCollisionGeometry::ResetEntry(&second);
    bool resolved=false;
    for(auto* p=static_cast<RigidBodyPrimitive*>(self.body.geometryList.next);p!=firstEnd;p=p->next) {
        if(!ObjectPrimitive(*p)||!p->SetCollision(&self.physical,&first))continue;
        for(auto* q=static_cast<RigidBodyPrimitive*>(other.body.geometryList.next);q!=secondEnd;q=q->next) {
            if(!ObjectPrimitive(*q)||!q->SetCollision(&other.physical,&second))continue;
            if(!DynamicsCollisionGeometry::FindIntersection(&first,&second,&first))continue;
            auto& geometry=*reinterpret_cast<ObjectCollisionGeometry*>(&first);
            if(ResolvePrimitiveContact(self,other,*p,*q,geometry))resolved=true;
        }
    }
    return resolved;
}
bool NativeBodiesIntersect(NativeCollisionBody first,NativeCollisionBody second) {
    if(!WithinPrimitiveReach(first,second))return false;
    auto* firstEnd=reinterpret_cast<RigidBodyPrimitive*>(&first.body.geometryList);
    auto* secondEnd=reinterpret_cast<RigidBodyPrimitive*>(&second.body.geometryList);
    DynamicsCollisionGeometry a{},b{};
    DynamicsCollisionGeometry::ResetEntry(&a);
    DynamicsCollisionGeometry::ResetEntry(&b);
    for(auto* p=static_cast<RigidBodyPrimitive*>(first.body.geometryList.next);p!=firstEnd;p=p->next) {
        if(!ObjectPrimitive(*p)||!p->SetCollision(&first.physical,&a))continue;
        for(auto* q=static_cast<RigidBodyPrimitive*>(second.body.geometryList.next);q!=secondEnd;q=q->next) {
            if(!ObjectPrimitive(*q)||!q->SetCollision(&second.physical,&b))continue;
            if(DynamicsCollisionGeometry::FindIntersection(&a,&b,&a))return true;
        }
    }
    return false;
}
}
