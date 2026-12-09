#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::ai::collisionnav {
using Value = void* NFS_THISCALL(void*);
using Frame = const void* NFS_THISCALL(void*);
struct GeometryTable {
    void* unk_00;
    Value* first;
    Value* second;
    Value* third;
    void* unk_10[37];
    Frame* frame;
};
struct BodyTable { void* unk_00[41]; Frame* frame; };
struct VehicleTable { void* unk_00[45]; Value* navigator; };
// Only this publication belongs to the collision-navigation boundary.
struct __attribute__((may_alias)) NavigatorState { unsigned char unk_00[0x78]; volatile unsigned state; };
static_assert(offsetof(GeometryTable, first) == 0x04);
static_assert(offsetof(GeometryTable, second) == 0x08);
static_assert(offsetof(GeometryTable, third) == 0x0c);
static_assert(offsetof(GeometryTable, frame) == 0xa4);
static_assert(offsetof(BodyTable, frame) == 0xa4);
static_assert(offsetof(VehicleTable, navigator) == 0xb4);
static_assert(offsetof(NavigatorState, state) == 0x78);
template<class T> const T* Table(void* object) {
    return *static_cast<const T* const*>(object);
}
} // namespace nfs::ai::collisionnav
