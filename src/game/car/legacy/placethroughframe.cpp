#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// PlaceThroughFrame, zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x005CAEA0, cdecl, three stack arguments, bare `ret`, and it reads no
// register it has not written. The first argument is a four-float rotation,
// the second the vector it writes and the third the vector it reads.
using RotateFn = void(const float* rotation, float* destination,
                      const float* source);
constexpr unsigned kRotate = 0x005CAEA0u;

}  // namespace

// 0x0069AA00, 60 bytes, thiscall, two stack arguments, `ret 0x8`;
// vtable_008AC448[104].
//
// Carries a point out of the object's own frame: the frame is the four-float
// rotation and the three-float origin that [[this+0x18]] begins with, the
// rotation is applied in place through 0x005CAEA0, and the origin is added
// only when the flag says so. The flag is read as a byte (`mov al,
// [esp+0x1c]`) after the call, not before, which is why it is read here from
// the argument rather than kept across.
void NFS_THISCALL PlaceThroughFrame_69aa00(void* self, float* point,
                                           bool with_origin) {
    const float* const frame =
        static_cast<const float*>(At<void*>(At<void*>(self, 0x18), 0x00));

    CodeAt<RotateFn>(kRotate)(frame, point, point);

    if (with_origin) {
        point[0] += frame[4];
        point[1] += frame[5];
        point[2] += frame[6];
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069aa00, nfs::car::PlaceThroughFrame_69aa00);
NFS_DIAGNOSTIC_CODE(0x0069aa00, nfs::car::PlaceThroughFrame_69aa00);
