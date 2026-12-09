#include "game/car/physics/object_collision.h"

#include "game/car/physics/body_separation.h"
#include "game/car/physics/collision_frame_builder.h"
#include "game/car/physics/pair_contact_solver.h"
#include "game/car/physics/rigidbody.h"
#include "game/car/physics/rigidbody_primitives.h"
#include "game/attrib/collections/array.h"
#include "game/math/transforms/transform.h"
#include "game/math/legacy/rawmath.h"
#include "game/message/events/arena.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib { void* DefaultValuePtr(unsigned); }

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using HalfWord = unsigned short __attribute__((may_alias));
using Penetrate = unsigned char NFS_THISCALL(RigidBody*, RigidBody*);
using Modify = void NFS_THISCALL(RigidBody*, RigidBody*, WorldContact*, CollisionFrame*);
using Member = void* NFS_THISCALL(void*);
using VectorLength = long double NFS_THISCALL(void*);
using Inverse = long double NFS_THISCALL(CollisionFrame*);
using BuildEvent = void* NFS_THISCALL(void*, ObjectCollisionInfo);
using DiscardEvent = void(void*, unsigned);
struct __attribute__((may_alias)) ResponseTable {
    unsigned char unknown_00[0x38];
    Modify* modify;
    Penetrate* penetrate;
};
struct __attribute__((may_alias)) MotionTable {
    unsigned char unknown_00[4];
    Member* member;
};
struct __attribute__((may_alias)) CollisionMember {
    unsigned char unknown_00[8];
    unsigned identity;
};
struct __attribute__((may_alias)) CollisionMaterial {
    unsigned char unknown_00[0x50];
    float axisScale[3];
    unsigned char unknown_5c[0x64];
    attrib::Array factors;
    float values[2];
};
static_assert(offsetof(ResponseTable, modify) == 0x38);
static_assert(offsetof(ResponseTable, penetrate) == 0x3c);
static_assert(offsetof(MotionTable, member) == 4);
static_assert(offsetof(CollisionMember, identity) == 8);
static_assert(offsetof(CollisionMaterial, factors) == 0xc0);
static_assert(offsetof(CollisionMaterial, values) == 0xc8);
static_assert(sizeof(WorldContact) == 0x20);
template<class T> T Capture(const T& value) {
    return static_cast<const volatile T&>(value);
}
RigidBody* Body(void* const* cell) {
    return static_cast<RigidBody*>(Capture(*cell));
}
const volatile ResponseTable* Table(RigidBody* body) {
    return *reinterpret_cast<const volatile ResponseTable* const volatile*>(body);
}
float Rounded(long double value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
float Zero() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
}
void CopyVector(void* destination, const void* source) {
    auto* const to = static_cast<volatile Word*>(destination);
    auto* const from = static_cast<const volatile Word*>(source);
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
}
CollisionMaterial* Material(RigidBody* body) {
    return reinterpret_cast<CollisionMaterial*>(static_cast<volatile RigidBody*>(body)->collisionPolicy);
}
const volatile float* MaterialElement(RigidBody* body, unsigned index) {
    CollisionMaterial* const material = Material(body);
    if (material->factors.Count() > index) return material->values + index;
    return static_cast<float*>(Named<decltype(attrib::DefaultValuePtr)>(&attrib::DefaultValuePtr)(4));
}
float Reach(volatile RigidBodyState* state, RigidBody* owner,
            const ContactVector& normal) {
    const long double z = normal.values[2];
    const long double y = normal.values[1];
    const long double x = normal.values[0];
    const long double firstZ = z * state->basis[2];
    const long double firstY = y * state->basis[1];
    const auto* const material = static_cast<const volatile CollisionMaterial*>(Material(owner));
    const long double first = (firstZ + firstY) + x * state->basis[0];
    const long double second = (z * state->basis[6] + y * state->basis[5]) + x * state->basis[4];
    const float third = Rounded((z * state->basis[10] + y * state->basis[9]) + x * state->basis[8]);
    const float firstScaled = Rounded(first * material->axisScale[0]);
    const long double secondScaled = second * material->axisScale[1];
    const long double thirdScaled = static_cast<long double>(third) * material->axisScale[2];
    const long double firstWide = firstScaled;
    const float square = Rounded((firstWide * firstWide + thirdScaled * thirdScaled) + secondScaled * secondScaled);
    return Rounded(Named<math::SquareRootRawFn>(&math::SquareRootRaw)(square));
}
void* MotionMember(RigidBody* body) {
    void* const motion = &body->motionTable;
    const auto* const table =
        *reinterpret_cast<const volatile MotionTable* const volatile*>(motion);
    return table->member(motion);
}
void CopyBack(volatile RigidBodyState* state, const CollisionFrame& frame) {
    CopyVector(const_cast<unsigned*>(state->angularVelocity), frame.angularVelocity.words);
    auto* const velocity = state->velocity;
    const auto* const from = static_cast<const volatile ContactVector*>(&frame.linearVelocity);
    velocity[0] = from->words[0];
    velocity[1] = from->words[1];
    const unsigned last = from->words[2];
    state->collisionFlags = state->collisionFlags | 0x40u;
    velocity[2] = last;
    state->modelingState = 0;
}
}

struct ObjectCollisionResponse::Operation {
    void* const* first;
    void* const* second;
    void* const* firstPrimitive;
    void* const* secondPrimitive;
    const unsigned* const* normal;
    const unsigned* const* point;
    const unsigned* depth;
    const unsigned* edge;
    void* volatile allocation;
    volatile bool armed;
    unsigned char result;
};

void ObjectCollisionResponse::ReleaseAllocation(void* payload) {
    auto& operation = *static_cast<Operation*>(payload);
    if (operation.armed) {
        operation.armed = false;
        CodeAt<DiscardEvent>(0x00627420u)(operation.allocation, 0x88u);
    }
}

void ObjectCollisionResponse::Respond(void* payload) {
    auto& operation = *static_cast<Operation*>(payload);
    RigidBody* const second = Body(operation.second);
    RigidBody* const first = Body(operation.first);
    const unsigned char firstAgrees = Table(first)->penetrate(first, second);
    const unsigned char secondAgrees = Table(second)->penetrate(second, first);
    if (secondAgrees == 0 || firstAgrees == 0) return;
    auto* const secondState = static_cast<volatile RigidBodyState*>(
        *static_cast<RigidBodyState* volatile*>(static_cast<volatile RigidBody*>(second)->state));
    auto* const firstState = static_cast<volatile RigidBodyState*>(
        *static_cast<RigidBodyState* volatile*>(static_cast<volatile RigidBody*>(first)->state));
    CollisionFrame firstFrame;
    CollisionFrame secondFrame;
    CollisionFrameBuilder(firstFrame).FromSource(&first->articulationSecondaryTable);
    CollisionFrameBuilder(secondFrame).FromSource(&second->articulationSecondaryTable);
    auto& firstFlags = *reinterpret_cast<volatile HalfWord*>(&firstState->collisionFlags);
    auto& secondFlags = *reinterpret_cast<volatile HalfWord*>(&secondState->collisionFlags);
    firstFlags = firstFlags | 8u;
    secondFlags = secondFlags | 8u;

    const volatile float* firstElement = MaterialElement(first, 0);
    const volatile float* secondElement = MaterialElement(second, 0);
    const long double secondFactor = *secondElement;
    const float product = Rounded(secondFactor * *firstElement);
    const float firstRoot = Rounded(Named<math::SquareRootRawFn>(&math::SquareRootRaw)(product));
    firstElement = MaterialElement(first, 1);
    secondElement = MaterialElement(second, 1);
    const long double secondFactor2 = *secondElement;
    const float product2 = Rounded(secondFactor2 * *firstElement);
    const long double secondRoot = Named<math::SquareRootRawFn>(&math::SquareRootRaw)(product2);
    const float smaller = Rounded(static_cast<long double>(firstRoot) < secondRoot ? firstRoot : secondRoot);

    const auto* const point = reinterpret_cast<const volatile ContactVector*>(Capture(*operation.point));
    WorldContact contact;
    contact.constraints.responseScale = smaller;
    contact.constraints.saturationScale = firstRoot;
    const auto* const normal = reinterpret_cast<const volatile ContactVector*>(Capture(*operation.normal));
    contact.normal.words[1] = normal->words[1];
    contact.point.words[1] = point->words[1];
    const unsigned normalX = normal->words[0];
    const unsigned normalZ = normal->words[2];
    contact.normal.words[0] = normalX;
    const unsigned pointX = point->words[0];
    contact.normal.words[2] = normalZ;
    const unsigned pointZ = point->words[2];
    contact.point.words[0] = pointX;
    contact.point.words[2] = pointZ;
    firstFrame.responseWeight = Reach(firstState, first, contact.normal);
    secondFrame.responseWeight = Reach(secondState, Body(operation.second), contact.normal);

    RigidBody* current = Body(operation.first);
    const auto* table = Table(current);
    RigidBody* other = Body(operation.second);
    table->modify(current, other, &contact, &firstFrame);
    current = Body(operation.second);
    table = Table(current);
    other = Body(operation.first);
    table->modify(current, other, &contact, &secondFrame);
    auto& firstResponse = static_cast<volatile CollisionFrame&>(firstFrame);
    auto& secondResponse = static_cast<volatile CollisionFrame&>(secondFrame);
    if (firstResponse.sourceStatus != 0 && secondResponse.sourceStatus != 0) {
        const long double firstValue = __builtin_bit_cast(float, firstResponse.unknowncc);
        if (firstValue > Zero()) {
            firstResponse.sourceStatus = 0;
            firstResponse.unknowncc = 0;
        }
        const long double secondValue = __builtin_bit_cast(float, secondResponse.unknowncc);
        if (secondValue > Zero()) {
            secondResponse.sourceStatus = 0;
            secondResponse.unknowncc = 0;
        }
    }
    const unsigned char edge = static_cast<unsigned char>(Capture(*operation.edge));
    const unsigned depth = Capture(*operation.depth);
    const unsigned char secondFixed = secondResponse.sourceStatus;
    RigidBody* const separatingSecond = Body(operation.second);
    const unsigned char firstFixed = firstResponse.sourceStatus;
    RigidBody* const separatingFirst = Body(operation.first);
    if (!BodySeparation(*separatingFirst).Apply(firstFixed, *separatingSecond,
            secondFixed, contact.normal.values, contact.point.values,
            __builtin_bit_cast(float, depth), edge)) return;
    CopyVector(firstFrame.worldOrigin, const_cast<const float*>(firstState->position));
    CopyVector(secondFrame.worldOrigin, const_cast<const float*>(secondState->position));
    if (!PairContactSolver(firstFrame).Resolve(secondFrame, contact, 0x20)) return;

    ObjectCollisionInfo info;
    ObjectCollisionInfo::Initialize(&info);
    const long double magnitudeWide = CodeAt<VectorLength>(0x00488650u)(firstFrame.normalImpulse);
    volatile float magnitude = static_cast<float>(magnitudeWide);
    const auto* const freshNormal = Capture(*operation.normal);
    CopyVector(info.normal.words, freshNormal);
    CopyVector(info.point.words, const_cast<const unsigned*>(point->words));
    unsigned flags = (info.flags & ~6u) | 1u;
    const unsigned anchored = firstResponse.limitKind == 2 || secondResponse.limitKind == 2 ? 1u : 0u;
    info.magnitude = Rounded(magnitudeWide);
    flags ^= ((anchored << 7) ^ flags) & 0x80u;
    CopyVector(info.tangentVelocity.words, firstFrame.tangentVelocity);
    CopyVector(info.normalVelocity.words, firstFrame.normalVelocity);
    CopyVector(info.firstVelocity.words, const_cast<const unsigned*>(firstState->velocity));
    CopyVector(info.secondVelocity.words, const_cast<const unsigned*>(secondState->velocity));
    info.flags = flags;

    CollisionFrame* weigh;
    if (firstResponse.sourceStatus == 0) {
        CopyBack(firstState, firstFrame);
        weigh = &firstFrame;
    } else {
        info.flags = flags | 8u;
        weigh = &secondFrame;
    }
    info.firstImpact = Rounded(CodeAt<Inverse>(0x0068a540u)(weigh) * static_cast<long double>(magnitude));
    if (secondResponse.sourceStatus == 0) {
        CopyBack(secondState, secondFrame);
        weigh = &secondFrame;
    } else {
        info.flags |= 0x20u;
        weigh = &firstFrame;
    }
    info.secondImpact = Rounded(CodeAt<Inverse>(0x0068a540u)(weigh) * static_cast<long double>(magnitude));

    math::Matrix4 firstTurn;
    math::Matrix4 secondTurn;
    reinterpret_cast<const math::Matrix4*>(const_cast<const float*>(firstState->basis))->TransposeTo(firstTurn);
    reinterpret_cast<const math::Matrix4*>(const_cast<const float*>(secondState->basis))->TransposeTo(secondTurn);
    const auto* member = static_cast<const volatile CollisionMember*>(MotionMember(Body(operation.first)));
    const long double firstX = static_cast<long double>(point->values[0]) - firstState->position[0];
    auto* primitive = static_cast<RigidBodyPrimitive*>(Capture(*operation.firstPrimitive));
    const unsigned firstSurface = static_cast<volatile RigidBodyPrimitive*>(primitive)->surfaceCollection;
    const unsigned firstIdentity = member->identity;
    info.firstOffset.values[0] = Rounded(firstX);
    const long double firstY = static_cast<long double>(point->values[1]) - firstState->position[1];
    info.firstIdentity = firstIdentity;
    info.firstOffset.values[1] = Rounded(firstY);
    info.firstSurface = firstSurface;
    info.firstOffset.values[2] = Rounded(static_cast<long double>(point->values[2]) - firstState->position[2]);
    firstTurn.Rotate(info.firstOffset.values, info.firstOffset.values);

    member = static_cast<const volatile CollisionMember*>(MotionMember(Body(operation.second)));
    const long double secondX = static_cast<long double>(point->values[0]) - secondState->position[0];
    const unsigned secondIdentity = member->identity;
    primitive = static_cast<RigidBodyPrimitive*>(Capture(*operation.secondPrimitive));
    const unsigned secondSurface = static_cast<volatile RigidBodyPrimitive*>(primitive)->surfaceCollection;
    info.secondOffset.values[0] = Rounded(secondX);
    const long double secondY = static_cast<long double>(point->values[1]) - secondState->position[1];
    info.secondIdentity = secondIdentity;
    info.secondOffset.values[1] = Rounded(secondY);
    info.secondSurface = secondSurface;
    info.secondOffset.values[2] = Rounded(static_cast<long double>(point->values[2]) - secondState->position[2]);
    secondTurn.Rotate(info.secondOffset.values, info.secondOffset.values);
    flags = info.flags;
    const unsigned firstLoose = (flags & 8u) == 0 && (firstState->collisionFlags & 2u) != 0 ? 1u : 0u;
    flags ^= ((firstLoose << 4) ^ flags) & 0x10u;
    const unsigned secondLoose = (flags & 0x20u) == 0 && (secondState->collisionFlags & 2u) != 0 ? 1u : 0u;
    flags ^= ((secondLoose << 6) ^ flags) & 0x40u;
    info.flags = flags;

    operation.allocation = message::EventArena::Allocate(0x88u);
    operation.armed = true;
    if (operation.allocation != nullptr)
        CodeAt<BuildEvent>(0x006211d0u)(operation.allocation, info);
    const unsigned char bits =
        *reinterpret_cast<const volatile unsigned char*>(&info.flags);
    operation.armed = false;
    if ((bits & 0x10u) != 0) Body(operation.first)->Detach();
    if ((bits & 0x40u) != 0) Body(operation.second)->Detach();
    operation.result = 1;
}

unsigned char ObjectCollisionResponse::ResolveArguments(void* const& first,
    void* const& second, void* const& firstPrimitive, void* const& secondPrimitive,
    const unsigned* const& normal, const unsigned* const& point,
    const unsigned& depth, const unsigned& edge) {
    Operation operation;
    operation.first = &first;
    operation.second = &second;
    operation.firstPrimitive = &firstPrimitive;
    operation.secondPrimitive = &secondPrimitive;
    operation.normal = &normal;
    operation.point = &point;
    operation.depth = &depth;
    operation.edge = &edge;
    operation.armed = false;
    operation.result = 0;
    platform::RunWithRuntimeCleanup(Respond, ReleaseAllocation, &operation);
    return operation.result;
}

unsigned char ObjectCollisionResponse::Resolve(RigidBody& first, RigidBody& second,
    RigidBodyPrimitive* firstPrimitive, RigidBodyPrimitive* secondPrimitive,
    const float* normal, const float* point, float depth, unsigned char edge) {
    void* firstValue = &first;
    void* secondValue = &second;
    void* firstItem = firstPrimitive;
    void* secondItem = secondPrimitive;
    const auto* normalWords = reinterpret_cast<const unsigned*>(normal);
    const auto* pointWords = reinterpret_cast<const unsigned*>(point);
    const unsigned depthWord = __builtin_bit_cast(unsigned, depth);
    const unsigned edgeWord = edge;
    return ResolveArguments(firstValue, secondValue, firstItem, secondItem,
        normalWords, pointWords, depthWord, edgeWord);
}
}  // namespace nfs::car
