#pragma once
#include "game/math/calculation.h"
#include "game/world/collision/world_queries.h"

namespace nfs::camera {
struct ArcHolder {
    virtual math::Calculation Rate() = 0;
    virtual math::Calculation Reach() = 0;
    virtual const float* Launch() = 0;
    virtual ~ArcHolder() = default;
};
struct ArcMover {
    virtual const float* Along() = 0;
    virtual const float* Anchor() = 0;
    virtual math::Calculation Pull() = 0;
    virtual ~ArcMover() = default;
};
struct ArcParts {
    virtual unsigned Count() = 0;
    virtual const float* Element(unsigned index) = 0;
    virtual math::Calculation Weight(unsigned index) = 0;
    virtual ~ArcParts() = default;
};
struct ArcSource {
    virtual ArcHolder* Holder() = 0;
    virtual ArcMover* FindMover() = 0;
    virtual ArcParts* FindParts() = 0;
    virtual bool FindAttributes(const void*& attributes) = 0;
    virtual const world::WWorldPos* GroundPlane() = 0;
    virtual ~ArcSource() = default;
};
// Attribute lifetime and database lookup are supplied by the runtime owner.
// The tuned lease exposes the real borrowed scalar field, not a math callback.
struct ArcAttributeLease { void* owner; const float* scale; };
struct ArcAttributeServices {
    virtual ArcAttributeLease CopyPhysicsVehicle(const void* source) = 0;
    virtual const void* ValueOrDefault(const ArcAttributeLease& source,
                                     unsigned key, unsigned defaultSize) = 0;
    virtual ArcAttributeLease BindTuned(const void* value) = 0;
    virtual void Release(ArcAttributeLease& lease) = 0;
    virtual ~ArcAttributeServices() = default;
};
struct ArcClearanceArguments {
    ArcSource* volatile source;
    volatile float span;
    float* volatile peak;
    float* volatile reached;
};
// 0x471cd0: part-weighted centre, ballistic trajectory and live ground probes.
float MeasureCameraArc(ArcClearanceArguments& incoming, ArcAttributeServices& attributes,
                       const world::WorldQueryScene& scene);
} // namespace nfs::camera
