#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// MaskMeetsFlags, zPhysics.obj.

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

// 0x0067BDD0. The mask is tested against the word at +0x34 of the subobject at
// +0x0C. Without a subobject the original still walks the mask through an
// emptied register, which comes to the same nothing.
int NFS_THISCALL MaskMeetsFlags_67bdd0(const void* self, unsigned mask) {
    const void* const holder = At<const void*>(self, 0xc);
    if (holder == nullptr) {
        return 0;
    }
    return (At<unsigned>(holder, 0x34) & mask) != 0u ? 1 : 0;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0067bdd0, nfs::car::MaskMeetsFlags_67bdd0);
NFS_DIAGNOSTIC_CODE(0x0067bdd0, nfs::car::MaskMeetsFlags_67bdd0);
