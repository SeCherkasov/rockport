#include "game/car/suspension/suspension_wheel.h"
#include "game/math/vectors/vector_constants.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car



// InitPosition, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

namespace {using Position66fe00Fn = const float* NFS_THISCALL(void* self);
using Fill66fe00Fn = void NFS_THISCALL(void* self, float* out);

}  // namespace

namespace {

// Slot 0x48 of the body -- thiscall, one word: dimensions for a point.
using Dimensions671730Fn = const float* NFS_THISCALL(void* self,
                                                     const float* point);
// Slots 0x54, 0x24 and 0x28 of the body -- thiscall, nothing.
using Word671730Fn = unsigned NFS_THISCALL(void* self);
// 0x00671530 -- thiscall, `ret 0x24`; answers a byte (the world
// position update's result).
using Init671730Fn = decltype(SuspensionWheel::PlaceContactEntry);

}  // namespace

// 0x00671730, 157 bytes. Wheel::InitPosition: the body's matrix with its
// position (and 1.0) as the last row, twice the dimension y at that
// point, and the body's slots 0x54, 0x24 and 0x28 go to 0x671530 with the
// zero motion at 0x8A2FB4 and the caller's tag. thiscall, `ret 0x8`; the
// second word of the caller is the tag, the first the body. The byte
// 0x671530 answers is passed on in al.
unsigned char NFS_THISCALL InitPosition_671730(void* self, void* body,
                                               unsigned tag) {
    float matrix[16];
    Slot<Fill66fe00Fn>(body, 0x40)(body, matrix);
    const float* const position = Slot<Position66fe00Fn>(body, 0x20)(body);
    float point[4];
    __builtin_memcpy(point, position, 12);
    const unsigned one = 0x3F800000u;
    __builtin_memcpy(&point[3], &one, 4);
    __builtin_memcpy(&matrix[12], point, 16);
    const float* const size =
        Slot<Dimensions671730Fn>(body, 0x48)(body, point);
    const float height = static_cast<float>(
        static_cast<long double>(size[1]) + size[1]);
    const unsigned third = Slot<Word671730Fn>(body, 0x54)(body);
    const unsigned second = Slot<Word671730Fn>(body, 0x24)(body);
    const unsigned first = Slot<Word671730Fn>(body, 0x28)(body);
    return ::nfs::Named<Init671730Fn>(&SuspensionWheel::PlaceContactEntry)(
        self, reinterpret_cast<const void*>(first),
        reinterpret_cast<const void*>(second), matrix,
        ::nfs::math::vectorConstants.zeroVector, 0, tag, 0, third,
        height);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00671730, nfs::car::InitPosition_671730);
NFS_DIAGNOSTIC_CODE(0x00671730, nfs::car::InitPosition_671730);
