#pragma once

#include "core/original.h"

namespace nfs::car {
struct RigidBody;
struct CollisionPrimitiveRequest;

// Builds the collision primitives owned by one rigid body. This view does not
// allocate another body or change the serialized object layout.
class RigidBodyGeometry {
public:
    explicit RigidBodyGeometry(RigidBody& body) : body_(body) {}
    unsigned AddSphere(unsigned radius, unsigned frame, unsigned surface,
                       unsigned flags, unsigned context);
    bool AddBox(const float* dimensions, unsigned frame, unsigned surface,
                unsigned name, unsigned flags, unsigned context);
    void Create();

    // The collector interface is the rigid body subobject at +0x68.
    bool PlaceRequestedPrimitive(CollisionPrimitiveRequest& request);
    static bool NFS_THISCALL PlaceRequestedPrimitiveEntry(
        void* collector, unsigned name, const float* dimensions, unsigned radius,
        const void* offset, const void* surface, const void* orientation, unsigned flags);

private:
    static unsigned DecodePrimitiveMask(unsigned char requestFlags);
    bool SubmitRequestedBox(CollisionPrimitiveRequest&, unsigned mask);
    bool SubmitRequestedSphere(CollisionPrimitiveRequest&, unsigned mask);
    struct Construction;
    static void Build(void* payload);
    static void ReleaseSurface(void* payload);
    RigidBody& body_;
};

class BodyCollisionRules {
public:
    static bool CanCollide(RigidBody& body, RigidBody& other);
    static bool NFS_THISCALL AllowsPair(const void* body, const void* other);
    static bool NFS_THISCALL AllowsSmackablePair(void* body, void* other);
    static bool NFS_THISCALL CanSleep(void* body);
    static bool NFS_THISCALL CanSmackableSleep(void* body);
};
}  // namespace nfs::car
