#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/legacy/class_008ac9b0.h"

// DiffersFromHeld, zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x0068BFE0. Zero when the held pointer at +0x08 and the argument name the
// same thing -- both absent, or both present with the same word at +0x04 --
// and one otherwise. The second argument is not read.
int NFS_THISCALL DiffersFromHeld_68bfe0(const void* self, const void* other, unsigned) {
    const auto* const obj = static_cast<const ::nfs::car::Class_008AC9B0*>(self);
    const void* const held = obj->field_8;
    if (other == nullptr) {
        return held == nullptr ? 0 : 1;
    }
    if (held == nullptr) {
        return 1;
    }
    return At<unsigned>(other, 0x4) == At<unsigned>(held, 0x4) ? 0 : 1;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0068bfe0, nfs::car::DiffersFromHeld_68bfe0);
NFS_DIAGNOSTIC_CODE(0x0068bfe0, nfs::car::DiffersFromHeld_68bfe0);
