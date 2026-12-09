#include "game/car/physics/rigidbody.h"
#include "game/car/physics/rigidbody_primitives.h"
#include "game/math/vectors/vector_constants.h"
namespace nfs::car {
// Native-width versions of 699B00/698240 and the 698270 source status query.
// The world runtime retains the collider pointer instead of an i686 context word.
bool RigidBody::IsImmobile() const {
    return collisionPolicy->immobile!=0 || (state[0]->collisionFlags&2)!=0;
}
bool RigidBody::CanCollideWithWorld() {
    return (state[0]->collisionFlags&0x40)!=0 && !collisionPolicy->disableWorld &&
        !IsImmobile() && worldCollider!=nullptr;
}
bool RigidBody::CanCollideWithGround() const {
    return !collisionPolicy->disableGround && state[0]->modelingState==0;
}
unsigned RigidBody::CollisionFlags() {
    return (state[0]->collisionFlags&1)!=0 || IsImmobile() ? 0 : 0x40;
}
RigidBodyPrimitive* RigidBodyPrimitive::Initialize(RigidBodyPrimitiveParameters p) {
    for(unsigned i=0;i<4;++i) orientation[i]=p.orientation[i];
    for(unsigned i=0;i<3;++i) {
        dimensionWords[i]=reinterpret_cast<const unsigned*>(p.dimensions)[i];
        offsetWords[i]=reinterpret_cast<const unsigned*>(p.offset)[i];
        previousCenterWords[i]=math::vectorConstants.ReadZeroVectorBits(i);
    }
    kind=p.kind;contextWord=p.context[0];flags=p.flags;surfaceCollection=p.surface[1];
    return this;
}
}
