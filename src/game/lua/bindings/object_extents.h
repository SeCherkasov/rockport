#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::lua {

struct __attribute__((may_alias)) ObjectExtentPoint {
    float x;
    float y;
    float z;
};
static_assert(sizeof(ObjectExtentPoint) == 12);
static_assert(offsetof(ObjectExtentPoint, z) == 8);

// Queries the object's extent visitor and accumulates the component maxima.
class ObjectExtents {
public:
    static void NFS_THISCALL Widen(void* destination, void* object);
    // Raw scalar words keep by-value transport free of an extra FP conversion.
    static ObjectExtentPoint* Grow(ObjectExtentPoint* destination,
        void** first, void** last, unsigned x, unsigned y, unsigned z);
    static ObjectExtentPoint* GrowTable(ObjectExtentPoint* destination,
        int index, unsigned x, unsigned y, unsigned z);

    struct __attribute__((may_alias)) GrowArguments {
        ObjectExtentPoint* destination;
        void** first;
        void** last;
        ObjectExtentPoint corner;
    };
    static ObjectExtentPoint* __attribute__((noipa)) GrowIncoming(
        volatile GrowArguments* original);

private:
    using ExtentVisitor = unsigned char NFS_THISCALL(void*, ObjectExtentPoint*);
    static bool Read(void* object, ObjectExtentPoint& result);
    static void Include(volatile float& current, float extent);
    static ObjectExtentPoint* __attribute__((noipa)) GrowTableRange(
        ObjectExtentPoint* destination, void** first, void** last,
        unsigned x, unsigned y, unsigned z);
};
static_assert(sizeof(ObjectExtents::GrowArguments) == 24);
static_assert(offsetof(ObjectExtents::GrowArguments, corner) == 12);

} // namespace nfs::lua
