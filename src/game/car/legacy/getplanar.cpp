#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// GetPlanar, zPhysicsBehaviors.obj.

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

// 0x00690E60, 55 bytes. Asks the object +0x34 for its body (slot +0x54,
// thiscall, no stack words), has the body fill a local three-word vector
// (slot +0x4C, thiscall, one word) and stores its first word through the
// first argument and its third through the second, each when not null.
// thiscall, `ret 0x8`.
using Get690e60BodyFn = void* NFS_THISCALL(void* self);
using Get690e60FillFn = void NFS_THISCALL(void* body, unsigned* out);

void NFS_THISCALL GetPlanar_690e60(void* self, unsigned* x, unsigned* z) {
    void* const owner = At<void*>(self, 0x34);
    void* const body = Slot<Get690e60BodyFn>(owner, 0x54)(owner);
    unsigned vector[3];
    Slot<Get690e60FillFn>(body, 0x4c)(body, vector);
    if (x != nullptr) {
        *x = vector[0];
    }
    if (z != nullptr) {
        *z = vector[2];
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00690e60, nfs::car::GetPlanar_690e60);
NFS_DIAGNOSTIC_CODE(0x00690e60, nfs::car::GetPlanar_690e60);
