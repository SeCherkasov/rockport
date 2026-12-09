#if defined(__x86_64__)
#include "game/car/physics/rigidbody_world_collision.h"
#include "game/car/physics/rigidbody.h"
#include "game/car/physics/rigidbody_collisions.h"
#include "game/car/physics/rigidbody_frame.h"
#include "game/car/physics/rigidbody_primitives.h"
#include "game/world/collision/contact_pipeline.h"
#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#include "game/math/transforms/transform.h"
#include <bit>
#include <cstring>

namespace nfs::sweep01 {
void TransformVectors_689d10(const float*, const float*, float*, int);
}
namespace nfs::car {
namespace {
template <class Real> float Narrow(Real value) {
    volatile float rounded = value;
    return rounded;
}
float Read(const volatile unsigned& word) { return std::bit_cast<float>(static_cast<unsigned>(word)); }
float* Point(DynamicsCollisionGeometry& value) { return reinterpret_cast<float*>(value.unk_70); }
float* Normal(DynamicsCollisionGeometry& value) { return reinterpret_cast<float*>(value.unk_80); }
template <class Fn> Fn* Slot(void* object, unsigned index) {
    return reinterpret_cast<Fn* const volatile*>(*static_cast<void* const volatile*>(object))[index];
}
using Ask = unsigned char NFS_THISCALL(void*);
bool AskBody(RigidBody& body, unsigned slot) { return Slot<Ask>(&body, slot)(&body) != 0; }
world::WorldQueryScene GroundQueryScene(const RigidBody& body,const RigidBodyWorldCollisionContext& context){
    // Update789CC0 selects collider+5C when body+EC is non-null; global
    // WCollisionMgr786750 remains the fallback for a genuinely absent owner.
    if(!body.worldCollider)return context.scene;
    const auto& collider=*static_cast<const world::WCollider*>(body.worldCollider);
    return {collider.Instances(),collider.TriangleGroups(),context.scene.defaultSurface};
}
struct BodyResponder final : world::CollisionResponder {
    BodyResponder(RigidBody& body, WorldCollisionServices& services) : body(body), services(services) {}
    bool Respond(world::CollisionContact& contact, float* point, void* extra) override {
        return math::WithPrecision([&]<class Real>() -> bool {
            auto& state = *body.state[0];
            state.collisionFlags |= 4u;
            BoundCollisionSurface surface = services.BindSurface(contact.barrier.surface);
            const auto* normal = reinterpret_cast<const float*>(contact.normal.data());
            const float depth = std::bit_cast<float>(contact.normal[3]);
            if (depth > 0) {
                // OnWCollide: x product is stored before the position add;
                // y and z stay wide until their respective position stores.
                const float first = Narrow(Real(normal[0]) * depth);
                const Real second = Real(normal[1]) * depth;
                const Real third = Real(normal[2]) * depth;
                state.position[0] = Narrow(Real(first) + state.position[0]);
                state.position[1] = Narrow(second + state.position[1]);
                state.position[2] = Narrow(third + state.position[2]);
            }
            const auto* primitive = static_cast<RigidBodyPrimitive*>(extra);
            const void* material = reinterpret_cast<const void*>(primitive->surfaceCollection);
            float cleared[3]{};
            WorldCollisionEvent event{};
            const float length =
                ResolveWorldCollision(body, normal, point, material, cleared, surface, services, &event);
            if (length > 0)
                services.Publish(event);
            services.ReleaseSurface(surface);
            return true; // The original OnWCollide handler always returns AL=1.
        });
    }
    RigidBody& body;
    WorldCollisionServices& services;
};
template <class Fn> void VisitPrimitives(RigidBody& body, Fn&& fn) {
    auto* sentinel = reinterpret_cast<RigidBodyPrimitive*>(&body.geometryList);
    auto* item = static_cast<RigidBodyPrimitive*>(body.geometryList.next);
    while (item != sentinel) {
        fn(*item);
        item = static_cast<volatile RigidBodyPrimitive*>(item)->next;
    }
}
} // namespace

// 6A7290: every accepted geometry contact first separates the body, then
// 698EA0 computes the two-frame impulse and publishes its actual velocities.
void CollideRigidBodyWorldBoxes(RigidBody& body, RigidBodyWorldCollisionContext& context, float timeStep) {
    math::WithPrecision([&]<class Real>() {
        if (context.worldBoxes.empty())
            return;
        DynamicsCollisionGeometry geometry, other;
        DynamicsCollisionGeometry::ResetEntry(&geometry);
        DynamicsCollisionGeometry::ResetEntry(&other);
        for (std::size_t index = 0; index < context.worldBoxes.size(); ++index) {
            float sourceVelocity[3];
            unsigned short packed = 0;
            world::ConfigureLiftedShape(context.worldBoxes[index], timeStep, other, sourceVelocity, packed);
            VisitPrimitives(body, [&](RigidBodyPrimitive& primitive) {
                const unsigned flags = static_cast<volatile RigidBodyPrimitive&>(primitive).flags;
                if ((flags & 1u) == 0 || (flags & 8u) != 0 ||
                    !primitive.SetCollision(body.state[0], &geometry))
                    return;
                if (!DynamicsCollisionGeometry::FindIntersection(&geometry, &other, &geometry))
                    return;
                const float weight = -Read(geometry.unk_ac);
                auto& state = *body.state[0];
                state.collisionFlags |= 8u;
                float* normal = Normal(geometry);
                for (unsigned axis = 0; axis < 3; ++axis)
                    state.position[axis] = Narrow(Real(normal[axis]) * weight + state.position[axis]);
                BoundCollisionSurface surface =
                    context.services.BindSurface(reinterpret_cast<const void*>(primitive.surfaceCollection));
                WorldCollisionEvent event{};
                // The shared surface table is the seventh original argument;
                // BindSurface resolves the same collection's response data.
                const bool accepted = ResolveWorldBoxCollision(
                    body, normal, Point(geometry), other, sourceVelocity, surface.collection,
                    context.services.SharedSurface(), context.services, event);
                context.services.ReleaseSurface(surface);
                if (accepted) {
                    state.collisionFlags |= 4u;
                    context.services.Publish(event);
                }
            });
        }
    });
}

// 6A7110: the broad sphere is only an early rejection for multiple shapes.
void CollideRigidBodyBarriers(RigidBody& body, RigidBodyWorldCollisionContext& context, float timeStep) {
    if (context.collider.Barriers().empty())
        return;
    DynamicsCollisionGeometry geometry;
    DynamicsCollisionGeometry::ResetEntry(&geometry);
    if (body.primitiveCount > 1) {
        float movement[3], extents[3];
        math::WithPrecision([&]<class Real>() {
            for (unsigned i = 0; i < 3; ++i) {
                movement[i] = Narrow(Real(body.state[0]->linearVelocity[i]) * timeStep);
                extents[i] = body.broadphaseRadius;
            }
        });
        DynamicsCollisionGeometry::ConfigureEntry(&geometry, body.state[0]->basis, body.state[0]->position,
                                                  extents, 2, movement);
        if (!world::CollideBodyWithBarriers(static_cast<unsigned char>(body.colliderWord), geometry,
                                            context.collider.Barriers(), nullptr, nullptr, false))
            return;
    }
    BodyResponder responder(body, context.services);
    VisitPrimitives(body, [&](RigidBodyPrimitive& primitive) {
        const unsigned flags = static_cast<volatile RigidBodyPrimitive&>(primitive).flags;
        if ((flags & 1u) == 0 || (flags & 8u) != 0 || !primitive.SetCollision(body.state[0], &geometry))
            return;
        world::CollideBodyWithBarriers(static_cast<unsigned char>(body.colliderWord), geometry,
                                       context.collider.Barriers(), &responder, &primitive,
                                       (flags & 0x10u) != 0);
    });
}

// 6BA510: keep probe order, the first sixteen accepted points, stable
// descending-depth insertion and the independent deepest-contact correction.
void SampleRigidBodyGround(RigidBody& body, RigidBodyWorldCollisionContext& context, float timeStep) {
    const auto groundScene=GroundQueryScene(body,context);
    math::WithPrecision([&]<class Real>() {
        auto& state = *body.state[0];
        state.unknown_5c = 0;
        const float speed = Narrow(nfs::SquareRoot(
            math::Calculation(Narrow(Real(state.linearVelocity[0]) * state.linearVelocity[0] +
                                     Real(state.linearVelocity[2]) * state.linearVelocity[2]))));
        float cog[3];
        reinterpret_cast<const math::Matrix4*>(state.basis)->Rotate(body.pivotOffset, cog);
        world::WWorldPos position = context.position;
        float normal[4];
        std::memcpy(normal, body.worldDimensions, 12);
        normal[3] = std::bit_cast<float>(body.field_dc);
        float deepest[4]{};
        const Real x = Real(body.extents[0]) * state.basis[1];
        const Real y = Real(body.extents[1]) * state.basis[5];
        const Real z = Real(body.extents[2]) * state.basis[9];
        const float depth = Narrow(nfs::SquareRoot(math::Calculation(Narrow(z * z + y * y + x * x))));
        const float ceiling = Narrow(Real(depth) + state.position[1]);
        GroundCollisionProbe probes[16];
        unsigned count = 0;
        auto probe = [&](const float* arm, const float* local, const void* surface) {
            float point[3];
            for (unsigned i = 0; i < 3; ++i)
                point[i] = Narrow(Real(state.position[i]) + arm[i]);
            const Real lift = (Real(arm[0]) - cog[0]) * state.angularRate[2] + state.linearVelocity[1];
            const Real turn = (Real(arm[2]) - cog[2]) * state.angularRate[0];
            Real slack = -((lift - turn) * timeStep);
            if (!(slack > 0))
                slack = 0;
            Real tolerance = (slack + Real(speed) * timeStep) + depth;
            const float high = Narrow(Real(ceiling) - point[1]);
            if (!(tolerance < high))
                tolerance = high;
            if (Real(.25f) > tolerance)
                tolerance = .25f;
            position.field_34_bits = std::bit_cast<unsigned>(Narrow(tolerance));
            world::UpdateWorldPosition(position, groundScene, point, normal, true, body.worldCollider!=nullptr, 1);
            if ((position.field_30_bits & 1u) == 0 || normal[3] <= std::bit_cast<float>(0x358637bdu))
                return;
            if (normal[3] > deepest[3])
                std::memcpy(deepest, normal, 16);
            auto& output = probes[count++];
            std::memcpy(output.arm.values, arm, 12);
            std::memcpy(output.normal.values, normal, 12);
            output.depth = normal[3];
            std::memcpy(output.localPoint.values, local, 12);
            output.bodySurface = surface;
            output.worldSurface = position.field_38;
        };
        constexpr float corners[32] = {-1, -1, 1, 1, 1, -1, 1, 1, 1, -1, -1, 1, -1, -1, -1, 1,
                                       -1, 1,  1, 1, 1, 1,  1, 1, 1, 1,  -1, 1, -1, 1,  -1, 1};
        VisitPrimitives(body, [&](RigidBodyPrimitive& primitive) {
            const unsigned flags = primitive.flags;
            if ((flags & 8u) != 0 || (flags & 4u) == 0 || primitive.kind != 1)
                return;
            math::Matrix4 local, world;
            reinterpret_cast<const math::Quaternion*>(primitive.orientation)->WriteAffine(local);
            for (unsigned row = 0; row < 3; ++row)
                for (unsigned col = 0; col < 3; ++col)
                    local.rows[row][col] = Narrow(Real(local.rows[row][col]) * primitive.dimensions[row]);
            std::memcpy(local.rows[3], primitive.offset, 12);
            local.rows[3][3] = 1;
            local.Multiply(*reinterpret_cast<const math::Matrix4*>(state.basis), world);
            float arms[32];
            sweep01::TransformVectors_689d10(corners, &world.rows[0][0], arms, 8);
            for (unsigned corner = 0; corner < 8 && count < 16; ++corner) {
                float localPoint[3];
                local.TransformPoint(corners + 4 * corner, localPoint);
                probe(arms + 4 * corner, localPoint,
                      reinterpret_cast<const void*>(primitive.surfaceCollection));
            }
        });
        for (const auto& mesh : context.meshes) {
            if (count >= 16)
                break;
            if ((mesh.flags & 1u) != 0)
                continue;
            for (const auto& vertex : mesh.vertices) {
                if (count >= 16)
                    break;
                float arm[4];
                sweep01::TransformVectors_689d10(vertex.data(), state.basis, arm, 1);
                probe(arm, vertex.data(), mesh.surface);
            }
        }
        if (count == 0)
            return;
        state.unknown_5c = static_cast<unsigned char>(count);
        for (unsigned i = 1; i < count; ++i) {
            const GroundCollisionProbe held = probes[i];
            unsigned at = i;
            while (at != 0 && held.depth > probes[at - 1].depth) {
                probes[at] = probes[at - 1];
                --at;
            }
            probes[at] = held;
        }
        ResolveGroundCollisionProbes(body, {probes, count}, context.services);
        if (deepest[3] > 0)
            for (unsigned i = 0; i < 3; ++i)
                state.position[i] = Narrow(Real(deepest[i]) * deepest[3] + state.position[i]);
    });
}

void RigidBodyCollisions::CollideWorld(RigidBodyWorldCollisionContext& context, float timeStep) {
    const bool enabled = AskBody(body_, 0x4c / 4);
    using Word = unsigned __attribute__((may_alias));
    const unsigned word = *reinterpret_cast<const volatile Word*>(&timeStep);
    const float step = std::bit_cast<float>(word);
    if (enabled) {
        CollideRigidBodyWorldBoxes(body_, context, step);
        CollideRigidBodyBarriers(body_, context, step);
    }
    if (!AskBody(body_, 0x50 / 4) || context.collider.Instances().empty())
        return;
    if (body_.collisionPolicy->instance3D == 0)
        SampleRigidBodyGround(body_, context, step);
    else {
        DynamicsCollisionGeometry geometry;
        DynamicsCollisionGeometry::ResetEntry(&geometry);
        BodyResponder responder(body_, context.services);
        VisitPrimitives(body_, [&](RigidBodyPrimitive& primitive) {
            const unsigned flags = primitive.flags;
            if ((flags & 1u) != 0 && (flags & 8u) == 0 && primitive.SetCollision(body_.state[0], &geometry))
                world::CollideBoxWithInstances(static_cast<unsigned char>(body_.colliderWord), geometry,
                                               context.collider.Instances(), &responder, &primitive);
        });
    }
}

void RigidBodyFrameCycle::EndFrame(RigidBodyWorldCollisionContext& context, float timeStep) {
    auto& state = *body_.state[0];
    if (state.modelingState == 0) {
        const float radius = body_.broadphaseRadius > 3.f ? body_.broadphaseRadius : 3.f;
        world::RefreshColliderQuery(context.refresh, state.position, radius, true);
        const auto groundScene=GroundQueryScene(body_,context);
        world::UpdateWorldPosition(context.position, groundScene, state.position, body_.worldDimensions,
                                   true, body_.worldCollider!=nullptr, 1);
        state.collisionFlags &= 0xfbu;
        if (context.collider.IsEmpty() == 0)
            RigidBodyCollisions(body_).CollideWorld(context, timeStep);
        ApplyDrag();
        const bool ready = AskBody(body_, 0x40 / 4);
        state.participationFlags &= 0xfbu;
        if (ready)
            state.modelingState = 1;
        return;
    }
    world::UpdateWorldPosition(context.position, context.scene, state.position, body_.worldDimensions, true,
                               false, 1);
    state.participationFlags &= 0xfbu;
}
} // namespace nfs::car
#endif
