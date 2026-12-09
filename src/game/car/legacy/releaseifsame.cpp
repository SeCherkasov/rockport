#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/legacy/class_008ac9b0.h"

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

// 0x0068C010. The same question as above, answered by letting the held pointer
// go when it names the same thing.
void NFS_THISCALL ReleaseIfSame_68c010(void* self, const void* other) {
    auto* const obj = static_cast<::nfs::car::Class_008AC9B0*>(self);
    const void* const held = obj->field_8;
    if (other == nullptr) {
        if (held == nullptr) {
            obj->field_8 = nullptr;
        }
        return;
    }
    if (held == nullptr) {
        return;
    }
    if (At<unsigned>(other, 0x4) == At<unsigned>(held, 0x4)) {
        obj->field_8 = nullptr;
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0068c010, nfs::car::ReleaseIfSame_68c010);
NFS_DIAGNOSTIC_CODE(0x0068c010, nfs::car::ReleaseIfSame_68c010);
