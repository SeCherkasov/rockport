#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/legacy/class_008ac62c.h"

// SetMaskedBits, zPhysicsBehaviors.obj.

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

// 0x006B6260. Bits struck out of the half-word at +0x1E and bits put back into
// it. The object is reached again for the second write rather than held, which
// is how the original reaches it.
void NFS_THISCALL SetMaskedBits_6b6260(void* self, unsigned clear,
                                       unsigned short set) {
    auto* const obj = static_cast<::nfs::car::Class_008AC62C*>(self);
    (*obj->field_10)->flags &=
        static_cast<unsigned short>(~clear);
    (*obj->field_10)->flags |= set;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006b6260, nfs::car::SetMaskedBits_6b6260);
NFS_DIAGNOSTIC_CODE(0x006b6260, nfs::car::SetMaskedBits_6b6260);
