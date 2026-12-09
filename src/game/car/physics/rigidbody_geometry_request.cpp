#include "game/car/physics/rigidbody_geometry.h"
#include "game/car/physics/rigidbody.h"
#include "core/hook.h"
#include <cstddef>

namespace nfs::car {
// These are the caller's original seven words, rather than a copied packet.
// Primitive creation receives the address of name and may write through it.
struct __attribute__((may_alias)) CollisionPrimitiveRequest {
    volatile unsigned name;
    volatile unsigned dimensions;
    volatile unsigned radius;
    volatile unsigned offset;
    volatile unsigned surface;
    volatile unsigned orientation;
    union {
        volatile unsigned flagsWord;
        struct { volatile unsigned char flags; unsigned char padding[3]; };
    };
};
static_assert(offsetof(CollisionPrimitiveRequest, dimensions) == 4);
static_assert(offsetof(CollisionPrimitiveRequest, radius) == 8);
static_assert(offsetof(CollisionPrimitiveRequest, offset) == 12);
static_assert(offsetof(CollisionPrimitiveRequest, surface) == 16);
static_assert(offsetof(CollisionPrimitiveRequest, orientation) == 20);
static_assert(offsetof(CollisionPrimitiveRequest, flags) == 24);
static_assert(sizeof(CollisionPrimitiveRequest) == 28);

namespace {
__attribute__((force_align_arg_pointer)) bool
PlaceIncoming(void* collector, CollisionPrimitiveRequest* request) {
    auto* body = reinterpret_cast<RigidBody*>(static_cast<unsigned char*>(collector) - 0x68);
    return RigidBodyGeometry(*body).PlaceRequestedPrimitive(*request);
}
}  // namespace

unsigned RigidBodyGeometry::DecodePrimitiveMask(unsigned char flags) {
    unsigned mask = (flags & 0x01u) != 0 ? 8u : 0u;
    if ((flags & 0x08u) != 0) mask |= 4u;
    if ((flags & 0x02u) != 0) mask |= 1u;
    if ((flags & 0x04u) != 0) mask |= 2u;
    return mask;
}

bool RigidBodyGeometry::PlaceRequestedPrimitive(CollisionPrimitiveRequest& request) {
    // Native samples only the low BYTE once, before considering either arm.
    const unsigned char flags = request.flags;
    if ((flags & 0x0eu) == 0) return false;
    const unsigned mask = DecodePrimitiveMask(flags);
    // Box has priority even when both selection bits are set. A refusal does
    // not fall back to the sphere arm.
    if ((flags & 0x40u) != 0) return SubmitRequestedBox(request, mask);
    if ((flags & 0x80u) != 0) return SubmitRequestedSphere(request, mask);
    return false;
}

bool RigidBodyGeometry::SubmitRequestedBox(CollisionPrimitiveRequest& request, unsigned mask) {
    // Preserve native outgoing home sampling order; name itself is not read.
    const unsigned surface = request.surface;
    const unsigned orientation = request.orientation;
    const unsigned offset = request.offset;
    const unsigned dimensions = request.dimensions;
    return AddBox(reinterpret_cast<const float*>(dimensions), offset, surface,
                  orientation, mask, reinterpret_cast<unsigned>(&request.name));
}

bool RigidBodyGeometry::SubmitRequestedSphere(CollisionPrimitiveRequest& request, unsigned mask) {
    const unsigned offset = request.offset;
    const unsigned surface = request.surface;
    const unsigned radius = request.radius;
    // The native branch observes AL of the provider's full-word result.
    return static_cast<unsigned char>(AddSphere(radius, offset, surface, mask,
        reinterpret_cast<unsigned>(&request.name))) != 0;
}

__attribute__((naked)) bool NFS_THISCALL
RigidBodyGeometry::PlaceRequestedPrimitiveEntry(void*, unsigned, const float*, unsigned,
                                               const void*, const void*, const void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $28"
                 : : "i"(&PlaceIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006A6DA0, nfs::car::RigidBodyGeometry::PlaceRequestedPrimitiveEntry);
NFS_DIAGNOSTIC_CODE(0x006A6DA0, nfs::car::RigidBodyGeometry::PlaceRequestedPrimitiveEntry);
