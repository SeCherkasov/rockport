#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/car/physics/rigidbody_geometry.h"
#include "game/math/vectors/vector_constants.h"
#include "game/world/collision/collisiongeometry_collection.h"

#include "game/car/physics/rigidbody.h"
#include "game/car/physics/rigidbody_primitives.h"
#include "game/attrib/collections/collection_handle.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs {
unsigned HashString(const char*);
namespace hash { unsigned long long Hash64String(const char*); }
}

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) GeometryPolicy {
    union { float origin[3]; Word originWords[3]; };
    unsigned char unknown_0c[0x9c];
    unsigned surfaceKey;
    unsigned unknown_ac;
    unsigned nameLow;
    unsigned nameHigh;
};
struct __attribute__((may_alias)) CollisionGeometry {
    unsigned char unknown_00[0x2c];
    void* collection;
};
static_assert(offsetof(GeometryPolicy, surfaceKey) == 0xa8);
static_assert(offsetof(GeometryPolicy, nameLow) == 0xb0);
static_assert(offsetof(GeometryPolicy, nameHigh) == 0xb4);
static_assert(offsetof(CollisionGeometry, collection) == 0x2c);

volatile GeometryPolicy* Policy(RigidBody& body) {
    return reinterpret_cast<volatile GeometryPolicy*>(
        static_cast<volatile RigidBody&>(body).collisionPolicy);
}
RigidBodyPrimitiveList& PrimitiveList(RigidBody& body) {
    return *reinterpret_cast<RigidBodyPrimitiveList*>(
        reinterpret_cast<unsigned char*>(&body) + 0x110);
}
}

unsigned RigidBodyGeometry::AddSphere(unsigned radius, unsigned frame,
                                     unsigned surface, unsigned flags,
                                     unsigned context) {
    const Word extents[3]{radius, radius, radius};
    return PrimitiveList(body_).AddWord({reinterpret_cast<const float*>(extents),
        reinterpret_cast<const float*>(frame), reinterpret_cast<const unsigned*>(surface),
        2, ::nfs::math::vectorConstants.identityQuaternion,
        flags | 0x10u, reinterpret_cast<const unsigned*>(context)});
}

bool RigidBodyGeometry::AddBox(const float* dimensions, unsigned frame,
                              unsigned surface, unsigned name, unsigned flags,
                              unsigned context) {
    const auto* const policy = Policy(body_);
    // The original captures all three origin components before the argument
    // vector, keeps the additions wide, then rounds z, x, y into the scratch.
    const long double originX = policy->origin[0];
    const Word originY = policy->originWords[1];
    const Word originZ = policy->originWords[2];
    const auto* const input = reinterpret_cast<const volatile Word*>(dimensions);
    union Component { Word bits; float value; };
    const Component x{input[0]};
    const Component y{input[1]};
    const long double pointX = originX + x.value;
    const long double pointY = static_cast<long double>(y.value) + Component{originY}.value;
    const Component z{input[2]};
    const long double pointZ = static_cast<long double>(z.value) + Component{originZ}.value;
    volatile float point[3];
    point[2] = pointZ;
    point[0] = pointX;
    point[1] = pointY;
    return PrimitiveList(body_).Add({const_cast<const float*>(point),
        reinterpret_cast<const float*>(frame), reinterpret_cast<const unsigned*>(surface),
        1, reinterpret_cast<const unsigned*>(name), flags,
        reinterpret_cast<const unsigned*>(context)});
}

struct RigidBodyGeometry::Construction {
    RigidBody* body;
    attrib::CollectionHandle surface;
    volatile bool armed;
};

void RigidBodyGeometry::ReleaseSurface(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (!state.armed) return;
    state.armed = false;
    state.surface.Release();
}

void RigidBodyGeometry::Build(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    RigidBody& body = *state.body;
    const unsigned surfaceKey = Policy(body)->surfaceKey;
    attrib::CollectionHandle::BindSurfaceKey(&state.surface, &surfaceKey);
    state.armed = true;
    auto* const geometry = reinterpret_cast<volatile CollisionGeometry*>(
        static_cast<volatile RigidBody&>(body).geometryWord);
    if (geometry != nullptr && geometry->collection != nullptr &&
        world::Collection::SubmitRunEntry(geometry->collection,
            reinterpret_cast<unsigned char*>(&body) + 0x68,
            const_cast<CollisionGeometry*>(geometry), &state.surface, 1) != 0) {
        ReleaseSurface(payload);
        return;
    }
    const char* const name = reinterpret_cast<const char*>(NFS_AT(sphereShapeToken));
    const unsigned long long shapeHash = Named<decltype(hash::Hash64String)>(
        &hash::Hash64String)(name);
    Named<decltype(HashString)>(&HashString)(name);
    const auto* const policy = Policy(body);
    if (policy->nameLow == static_cast<unsigned>(shapeHash) &&
        policy->nameHigh == static_cast<unsigned>(shapeHash >> 32)) {
        const auto& fields = static_cast<const volatile RigidBody&>(body);
        long double largest = fields.field_e8;
        volatile float candidate = fields.field_e4;
        if (candidate > largest) largest = candidate;
        candidate = fields.field_e0;
        if (candidate > largest) largest = candidate;
        volatile float extent[3];
        extent[0] = largest;
        extent[1] = largest;
        extent[2] = largest;
        PrimitiveList(body).Add({const_cast<const float*>(extent),
            ::nfs::math::vectorConstants.zeroVector,
            reinterpret_cast<const unsigned*>(&state.surface), 2,
            ::nfs::math::vectorConstants.identityQuaternion, 0x13u,
            reinterpret_cast<const unsigned*>(NFS_AT(sharedNullGameKey))});
    } else {
        RigidBodyGeometry(body).AddBox(&body.field_e0, reinterpret_cast<unsigned>(::nfs::math::vectorConstants.zeroVector),
            reinterpret_cast<unsigned>(&state.surface), reinterpret_cast<unsigned>(::nfs::math::vectorConstants.identityQuaternion),
            7, NFS_AT(sharedNullGameKey));
    }
    ReleaseSurface(payload);
}

void RigidBodyGeometry::Create() {
    Construction state;
    state.body = &body_;
    state.armed = false;
    platform::RunWithRuntimeCleanup(Build, ReleaseSurface, &state);
}
}  // namespace nfs::car
