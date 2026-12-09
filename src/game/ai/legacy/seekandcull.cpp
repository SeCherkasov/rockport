#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// Cull, SeekStraight, zAI.obj.

namespace nfs::ai {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

struct Vector3 {
    float x;
    float y;
    float z;
};

}  // namespace

// 0x00413400, 306 bytes. Seeks straight at a position. The rigid body
// (+0x4C) gives its position (slot +0x20, copied), its forward vector
// (slot +0x34 into a local) and its velocity (slot +0x24, copied); the
// target (slot +0x64 of the AI at +0x48) is asked for its velocity (the
// object at +0x1C, slot +0x54 then +0x24) and the answer dropped, and the
// speed is the root (0x005C5E80) of the rounded z*z + x*x + y*y, also
// dropped. *distance is the root of the rounded XZ sum of squares of the
// wide differences position - target. *seek is (0 + target) - position
// per component, every read before the first write, from a zero vector
// the original spells as three zero words; wide, z rounded between
// (`fstp` at 0x0041350E). Thiscall, `ret 0xc`.
using Seek413400VectorFn = const Vector3* NFS_THISCALL(void* self);
using Seek413400ForwardFn = void NFS_THISCALL(void* self, Vector3* out);
using Seek413400TargetFn = void* NFS_THISCALL(void* self);
using Seek413400ObjectFn = void* NFS_THISCALL(void* self);
using Seek413400RootFn = long double(float value);

void NFS_THISCALL SeekStraight_413400(void* self, Vector3* seek,
                                      const Vector3* target,
                                      float* distance) {
    void* const body = At<void*>(self, 0x4c);
    const Vector3 position = *Slot<Seek413400VectorFn>(body, 0x20)(body);
    Vector3 forward;
    Slot<Seek413400ForwardFn>(At<void*>(self, 0x4c), 0x34)(
        At<void*>(self, 0x4c), &forward);
    const Vector3 velocity = *Slot<Seek413400VectorFn>(
        At<void*>(self, 0x4c), 0x24)(At<void*>(self, 0x4c));
    void* const ai = At<void*>(self, 0x48);
    void* const aim = Slot<Seek413400TargetFn>(ai, 0x64)(ai);
    void* const mover = At<void*>(aim, 0x1c);
    if (mover != nullptr) {
        void* const object = Slot<Seek413400ObjectFn>(mover, 0x54)(mover);
        Slot<Seek413400VectorFn>(object, 0x24)(object);
    }
    ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(static_cast<float>(
        static_cast<long double>(velocity.z) * velocity.z +
        static_cast<long double>(velocity.x) * velocity.x +
        static_cast<long double>(velocity.y) * velocity.y));
    const long double dz = static_cast<long double>(position.z) - target->z;
    const long double dx = static_cast<long double>(position.x) - target->x;
    *distance = static_cast<float>(::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(static_cast<float>(dx * dx + dz * dz)));
    const float zero = ::nfs::Opaque(0.0f);
    const long double x = static_cast<long double>(zero) + target->x;
    const long double y = static_cast<long double>(zero) + target->y;
    volatile float slot =
        static_cast<float>(static_cast<long double>(zero) + target->z);
    seek->x = static_cast<float>(x - position.x);
    seek->y = static_cast<float>(y - position.y);
    seek->z = static_cast<float>(static_cast<long double>(slot) - position.z);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00413400, nfs::ai::SeekStraight_413400);
NFS_DIAGNOSTIC_CODE(0x00413400, nfs::ai::SeekStraight_413400);
