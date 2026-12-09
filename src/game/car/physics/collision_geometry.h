#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::car {

// The observed 0xB0-byte geometry view; no allocation or destruction is implied.
struct __attribute__((may_alias)) DynamicsCollisionGeometry {
    struct Row {
        volatile unsigned x, y, z, unk_0c;
    };
    Row centre;
    Row basis[3];
    Row scaledBasis[3];
    unsigned char unk_70[12];
    volatile unsigned unk_7c;
    unsigned char unk_80[12];
    volatile unsigned unk_8c;
    volatile unsigned extentX, extentY, extentZ;
    volatile unsigned short shape;
    volatile unsigned short unk_9e;
    volatile unsigned motionX, motionY, motionZ;
    volatile unsigned unk_ac;

    static void* NFS_THISCALL ResetEntry(void* self);
    static void NFS_THISCALL ConfigureEntry(void* self, const float* basis,
        const float* centre, const float* extents, int shape,
        const float* motion);
    static void* NFS_THISCALL ConstructEntry(void* self, const float* basis,
        const float* centre, const float* extents, int shape,
        const float* motion);

    // AL is the contact result; the raw entry also forwards the handler EAX.
    static unsigned char FindIntersection(void* first, void* second, void* record);

private:
    friend struct DynamicsCollisionQueryEntries;
    void ClearIntersectionRecord();
    static unsigned QueryIncoming(DynamicsCollisionGeometry* heldFirst,
        DynamicsCollisionGeometry* heldRecord, volatile unsigned* incoming);
    friend struct DynamicsCollisionGeometryEntries;
    void ConfigureIncoming(volatile unsigned* incoming);
    void ConfigureSphere(volatile unsigned* incoming);
    void ConfigureBox(volatile unsigned* incoming);
    void ResetDerivedState();
};
static_assert(sizeof(DynamicsCollisionGeometry::Row) == 0x10);
static_assert(offsetof(DynamicsCollisionGeometry, basis) == 0x10);
static_assert(offsetof(DynamicsCollisionGeometry, scaledBasis) == 0x40);
static_assert(offsetof(DynamicsCollisionGeometry, unk_7c) == 0x7c);
static_assert(offsetof(DynamicsCollisionGeometry, unk_8c) == 0x8c);
static_assert(offsetof(DynamicsCollisionGeometry, extentX) == 0x90);
static_assert(offsetof(DynamicsCollisionGeometry, shape) == 0x9c);
static_assert(offsetof(DynamicsCollisionGeometry, motionX) == 0xa0);
static_assert(offsetof(DynamicsCollisionGeometry, unk_ac) == 0xac);
static_assert(sizeof(DynamicsCollisionGeometry) == 0xb0);

} // namespace nfs::car
