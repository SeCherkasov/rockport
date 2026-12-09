#include "game/car/physics/collision_geometry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/physics/rigidbody.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car
namespace nfs::sweep38 {
}  // namespace nfs::sweep38
namespace nfs::world {
void* NFS_THISCALL Construct_4048c0(void* self);
}  // namespace nfs::world



// 0x006A7110 -- collide a rigid body with the barriers near it. Thiscall with
// one float on the stack (`ret 0x4` at 0x006A728A); the only caller is
// 0x006BB4D0.
//
// The barriers are a vector of forty-byte records at [+0xEC]+0x4C, begin at
// +0x4 and end at +0x8 of it. The body gives up at once when begin is null
// or the vector is empty -- the count is `(end - begin) / 40`, a signed
// division MSVC spells as a multiply by 0x66666667 and a shift of four, and
// the count is spilled and never read again.
//
// Two objects are built on the frame, a 0x58-byte collision record through
// 0x004048C0 and a 0xB0-byte geometry through 0x00487690. The record is not
// read again after its constructor; the call stays because the original
// makes it.
//
// When the body's +0x11C is above one, the geometry is set up as a box
// (shape 2) around the shape reached through [+0x78]: its basis at +0x70,
// its centre at +0x10, extents that are the radius at +0x118 three times,
// and a motion that is the triple at +0x20 scaled by the argument. The
// geometry is then tested against the barriers, with the collision-mask
// word at +0x104 and the kind 3 as the query, and a miss ends the body.
//
// Then every primitive in the ring at +0x110 whose flags at +0x44 have bit
// 0 set and bit 3 clear gets its own collision against the same shape
// through 0x0068B8B0, and when that answers yes it is tested against the
// barriers with bit 4 of its flags as the last word. That word is a byte in
// the original's frame, pushed as a whole word; the callee reads only the
// low byte (`mov al,[esp+0x1e8]` at 0x00772F80).
//
// The query is two words in the frame. The original keeps it at two
// different places for the two tests; one local does the same work.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x004048C0 and 0x00487690, both ours (nfs::world::Construct_4048c0 and
// nfs::car::DynamicsCollisionGeometry::ResetEntry). Thiscall, nothing on the stack.
using ConstructFn = void* NFS_THISCALL(void*);

// 0x004876F0, ours: nfs::car::DynamicsCollisionGeometry::ConfigureEntry. Thiscall,
// `ret 0x14`.
using GeometrySetFn = void NFS_THISCALL(void*, const float*, const float*,
                                        const float*, int, const float*);

// 0x00772DA0 -- test a geometry against a barrier vector. Thiscall on the
// two-word query, `ret 0x14`, answers a byte.
using BarrierTestFn = unsigned char NFS_THISCALL(void*, void*, void*, void*,
                                                 void*, unsigned char);

// 0x0068B8B0 -- a primitive's own collision against a shape. Thiscall,
// `ret 0x8`, answers a byte.
using PrimitiveFn = unsigned char NFS_THISCALL(void*, void*, void*);

}  // namespace

void NFS_THISCALL DoBarrierCollision_6a7110(void* self, float scale) {
    auto* const rigidBody = static_cast<::nfs::car::RigidBody*>(self);
    unsigned char* const holder =
        static_cast<unsigned char*>(rigidBody->field_ec) + 0x4c;
    unsigned char* const begin = At<unsigned char*>(holder, 0x4);
    if (begin == nullptr) {
        return;
    }
    if ((At<unsigned char*>(holder, 0x8) - begin) / 40 == 0) {
        return;
    }

    void* const shape = *At<void**>(self, 0x78);
    alignas(4) unsigned char record[0x58];
    alignas(4) unsigned char geometry[0xb0];
    ::nfs::Named<ConstructFn>(&::nfs::world::Construct_4048c0)(record);
    ::nfs::Named<ConstructFn>(&::nfs::car::DynamicsCollisionGeometry::ResetEntry)(geometry);

    void* const barriers =
        static_cast<unsigned char*>(rigidBody->field_ec) + 0x4c;
    unsigned query[2];

    if (At<unsigned>(self, 0x11c) > 1) {
        float motion[3];
        motion[0] = At<float>(shape, 0x20) * scale;
        motion[1] = At<float>(shape, 0x24) * scale;
        motion[2] = At<float>(shape, 0x28) * scale;
        const float radius = At<float>(self, 0x118);
        const float extents[3] = {radius, radius, radius};
        ::nfs::Named<GeometrySetFn>(&::nfs::car::DynamicsCollisionGeometry::ConfigureEntry)(
            geometry, &At<float>(shape, 0x70), &At<float>(shape, 0x10),
            extents, 2, motion);

        query[0] = At<unsigned>(self, 0x104);
        query[1] = 3;
        if (::nfs::CodeAt<BarrierTestFn>(0x00772da0u)(
                query, geometry, barriers, nullptr, nullptr, 0) == 0) {
            return;
        }
    }

    unsigned char* const anchor = static_cast<unsigned char*>(self) + 0x110;
    for (unsigned char* item = *reinterpret_cast<unsigned char**>(anchor);
         item != anchor; item = *reinterpret_cast<unsigned char**>(item)) {
        const unsigned flags = At<unsigned>(item, 0x44);
        if ((flags & 1u) == 0 || (flags & 8u) != 0) {
            continue;
        }
        if (::nfs::CodeAt<PrimitiveFn>(0x0068b8b0u)(item, shape, geometry) ==
            0) {
            continue;
        }
        const unsigned char touched =
            static_cast<unsigned char>((At<unsigned>(item, 0x44) >> 4) & 1u);
        query[0] = At<unsigned>(self, 0x104);
        query[1] = 3;
        ::nfs::CodeAt<BarrierTestFn>(0x00772da0u)(
            query, geometry, barriers, static_cast<unsigned char*>(self) + 0x64,
            item, touched);
    }
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006a7110, nfs::math::DoBarrierCollision_6a7110);
NFS_DIAGNOSTIC_CODE(0x006a7110, nfs::math::DoBarrierCollision_6a7110);
