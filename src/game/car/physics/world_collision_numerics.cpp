#include "game/car/physics/world_collision_numerics.h"
#include "game/car/physics/rigidbody.h"
#include "game/car/physics/collision_frame_builder.h"
#include "game/car/physics/pair_contact_solver.h"
#include "game/car/physics/world_contact_solver.h"
#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#include <bit>
#include <cstring>

namespace nfs::car {
namespace {
template <class Real> float Narrow(Real value) {
    volatile float rounded = value;
    return rounded;
}
void Copy(float* target, const float* source) { std::memcpy(target, source, 12); }
float Policy(RigidBody& body, unsigned offset) {
    return *reinterpret_cast<const volatile float*>(
        reinterpret_cast<const unsigned char*>(body.collisionPolicy) + offset);
}
template <class Real>
float ResponseWeight(RigidBody& body, const float* normal, unsigned scaleOffset, bool ground) {
    const auto& state = *body.state[0];
    const Real x = ground ? (Real(normal[1]) * state.basis[1] + Real(normal[2]) * state.basis[2]) +
                                Real(normal[0]) * state.basis[0]
                          : (Real(normal[2]) * state.basis[2] + Real(normal[1]) * state.basis[1]) +
                                Real(normal[0]) * state.basis[0];
    const Real y = (Real(normal[2]) * state.basis[6] + Real(normal[1]) * state.basis[5]) +
                   Real(normal[0]) * state.basis[4];
    const Real z = ground ? (Real(normal[1]) * state.basis[9] + Real(normal[2]) * state.basis[10]) +
                                Real(normal[0]) * state.basis[8]
                          : (Real(normal[2]) * state.basis[10] + Real(normal[1]) * state.basis[9]) +
                                Real(normal[0]) * state.basis[8];
    const float keptZ = Narrow(z);
    const float scaledX = Narrow(x * Policy(body, scaleOffset));
    const Real scaledY = y * Policy(body, scaleOffset + 4);
    const Real scaledZ = Real(keptZ) * Policy(body, scaleOffset + 8);
    const float square = Narrow((scaledZ * scaledZ + scaledY * scaledY) + Real(scaledX) * scaledX);
    return Narrow(nfs::SquareRoot(math::Calculation(square)));
}
template <class Real> float ImpulseLength(const CollisionFrame& frame) {
    const float* value = frame.normalImpulse;
    const float square =
        Narrow((Real(value[0]) * value[0] + Real(value[1]) * value[1]) + Real(value[2]) * value[2]);
    return Narrow(nfs::SquareRoot(math::Calculation(square)));
}
template <class Real>
void FillEvent(RigidBody& body, const CollisionFrame& frame, const WorldContact& contact,
               const void* firstSurface, const void* secondSurface, unsigned flags,
               WorldCollisionServices& services, WorldCollisionEvent& event, bool boxOrder = false) {
    auto& state = *body.state[0];
    event.magnitude = ImpulseLength<Real>(frame);
    if (boxOrder)
        Copy(event.firstVelocity.values, state.linearVelocity);
    Copy(event.point.values, contact.point.values);
    Copy(event.normal.values, contact.normal.values);
    event.firstSurface = firstSurface;
    event.secondSurface = secondSurface;
    event.firstIdentity = services.Identity(body);
    event.flags = (flags & ~0x80u) | (frame.limitKind == 2 ? 0x80u : 0u);
    if (!boxOrder)
        Copy(event.firstVelocity.values, state.linearVelocity);
    Copy(event.normalVelocity.values, frame.normalVelocity);
    Copy(event.tangentVelocity.values, frame.tangentVelocity);
    const Real share = frame.velocityScale.value > 0 ? Real(1) / frame.velocityScale.value : Real(0);
    event.firstImpact = Narrow(share * event.magnitude);
    event.secondImpact = 0;
}
void PublishVelocity(RigidBody& body, const CollisionFrame& frame) {
    Copy(body.state[0]->angularRate, frame.angularVelocity.values);
    Copy(body.state[0]->linearVelocity, frame.linearVelocity.values);
}
} // namespace

float ResolveWorldCollision(RigidBody& body, const float* normal, const float* point, const void* bodySurface,
                            const float* offset, BoundCollisionSurface& surface,
                            WorldCollisionServices& services, WorldCollisionEvent* event) {
    return math::WithPrecision([&]<class Real>() -> float {
        CollisionFrame frame;
        CollisionFrameBuilder(frame).FromSource(&body.articulationSecondaryTable);
        WorldContact contact{};
        const float* first = services.Coefficient(body, 0xd0, 0);
        const float* low = services.Coefficient(body, 0xd0, 0);
        const float* high = services.Coefficient(body, 0xd0, 1);
        const float chosen = *high < *low ? *high : *low;
        Copy(contact.point.values, point);
        Copy(contact.normal.values, normal);
        contact.constraints = {Narrow(Real(chosen) * surface.collisionReach),
                               Narrow(Real(*first) * surface.collisionReach)};
        frame.responseWeight = ResponseWeight<Real>(body, normal, 0x70, false);
        services.PlaceContact(body, surface, contact, frame);
        const float movedZ = Narrow(Real(frame.linearVelocity.values[2]) - offset[2]);
        const Real movedY = Real(frame.linearVelocity.values[1]) - offset[1];
        const float movedX = Narrow(Real(frame.linearVelocity.values[0]) - offset[0]);
        frame.linearVelocity.values[0] = movedX;
        frame.linearVelocity.values[2] = movedZ;
        frame.linearVelocity.values[1] = Narrow(movedY);
        if (!WorldContactSolver(frame).Resolve(contact, 16))
            return 0;
        const float length = ImpulseLength<Real>(frame);
        if (event) {
            FillEvent<Real>(body, frame, contact, bodySurface, surface.collection, 2, services, *event);
            for (unsigned i = 0; i != 3; ++i)
                event->firstOffset.values[i] = Narrow(Real(point[i]) - body.state[0]->position[i]);
            services.ReportOffset(body, event->firstOffset.values);
        }
        Copy(body.state[0]->angularRate, frame.angularVelocity.values);
        for (unsigned i = 0; i != 3; ++i)
            body.state[0]->linearVelocity[i] = Narrow(Real(frame.linearVelocity.values[i]) + offset[i]);
        return length;
    });
}

bool ResolveWorldBoxCollision(RigidBody& body, const float* normal, const float* point,
                              const DynamicsCollisionGeometry& source, const float* sourceVelocity,
                              const void* bodySurface, BoundCollisionSurface& surface,
                              WorldCollisionServices& services, WorldCollisionEvent& event) {
    return math::WithPrecision([&]<class Real>() -> bool {
        CollisionFrame frame, other;
        CollisionFrameBuilder(frame).FromSource(&body.articulationSecondaryTable);
        const Real a = Real(std::bit_cast<float>(source.extentZ)) * 2;
        const Real b = Real(std::bit_cast<float>(source.extentY)) * 2;
        const Real c = Real(std::bit_cast<float>(source.extentX)) * 2;
        const float cc = Narrow(c * c);
        const Real aa = a * a, bb = b * b;
        float inertia[3];
        inertia[0] = Narrow(Real(Narrow((aa + bb) * Real(.5f))) * 1000000.f);
        inertia[1] = Narrow(Real(Narrow((aa + Real(cc)) * Real(.5f))) * 1000000.f);
        inertia[2] = Narrow((bb + Real(cc)) * Real(.5f) * 1000000.f);
        const float zero[3]{};
        CollisionFrameBuilder(other).FromValues(source.basis, 1000000.f, inertia, zero, sourceVelocity, zero,
                                                reinterpret_cast<const float*>(&source));
        WorldContact contact{};
        // 698FE0 holds the first pointer, then reads the other two elements.
        const float* held = services.Coefficient(body, 0xc0, 0);
        const float* second = services.Coefficient(body, 0xc0, 1);
        const float* first = services.Coefficient(body, 0xc0, 0);
        const float smaller = *first < *second ? *first : *second;
        Copy(contact.point.values, point);
        Copy(contact.normal.values, normal);
        contact.constraints = {Narrow(Real(smaller) * surface.collisionReach),
                               Narrow(Real(*held) * surface.collisionReach)};
        frame.responseWeight = ResponseWeight<Real>(body, normal, 0x70, false);
        services.PlaceContact(body, surface, contact, frame);
        frame.sourceStatus = 0;
        frame.unknowncc = 0;
        other.sourceStatus = 1;
        other.unknowncc = 0;
        if (!PairContactSolver(frame).Resolve(other, contact, 32))
            return false;
        FillEvent<Real>(body, frame, contact, bodySurface, surface.collection, 2, services, event, true);
        Copy(event.secondVelocity.values, sourceVelocity);
        for (unsigned i = 0; i != 3; ++i)
            event.firstOffset.values[i] = Narrow(Real(point[i]) - body.state[0]->position[i]);
        services.ReportOffset(body, event.firstOffset.values);
        PublishVelocity(body, frame);
        body.state[0]->modelingState = 0;
        return true;
    });
}

bool ResolveGroundCollisionProbes(RigidBody& body, std::span<const GroundCollisionProbe> probes,
                                  WorldCollisionServices& services) {
    return math::WithPrecision([&]<class Real>() -> bool {
        const float first = *services.Coefficient(body, 0xe0, 0);
        const float* low = services.Coefficient(body, 0xe0, 0);
        const float* high = services.Coefficient(body, 0xe0, 1);
        const float chosen = *high < *low ? *high : *low;
        for (const auto& probe : probes) {
            CollisionFrame frame;
            CollisionFrameBuilder(frame).FromSource(&body.articulationSecondaryTable);
            BoundCollisionSurface surface = services.BindSurface(probe.worldSurface);
            WorldContact contact{};
            for (unsigned i = 0; i != 3; ++i)
                contact.point.values[i] = Narrow(Real(probe.arm.values[i]) + body.state[0]->position[i]);
            Copy(contact.normal.values, probe.normal.values);
            contact.constraints = {Narrow(Real(chosen) * surface.groundReach),
                                   Narrow(Real(first) * surface.groundReach)};
            frame.responseWeight = ResponseWeight<Real>(body, probe.normal.values, 0x40, true);
            for (unsigned i = 0; i != 3; ++i)
                frame.inertiaDiagonal[i] = Policy(body, 0x80 + 4 * i);
            if (!WorldContactSolver(frame).Resolve(contact, 16)) {
                services.ReleaseSurface(surface);
                continue;
            }
            WorldCollisionEvent event{};
            FillEvent<Real>(body, frame, contact, probe.bodySurface, surface.collection, 3, services, event);
            Copy(event.firstOffset.values, probe.localPoint.values);
            services.Publish(event);
            PublishVelocity(body, frame);
            services.ReleaseSurface(surface);
            return true;
        }
        return false;
    });
}
} // namespace nfs::car
