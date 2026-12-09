#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// RaiseSettledFlags, zCamera.obj.

namespace nfs::camera {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace

// 0x00473220. Two flags raised on the owner when the given record names it and
// its reading at +0xB4 has not risen past zero -- see the header for the
// branch.
void NFS_THISCALL RaiseSettledFlags(void* self, const void* record) {
    void* const owner = At<void*>(self, 0x30);
    if (owner == nullptr) return;
    if (At<unsigned>(record, 0x10) != At<unsigned>(owner, 0x94)) return;
    void* const state = At<void*>(self, 0x28);
    if (At<float>(state, 0xb4) <= Constant(NFS_AT_INT(sharedFloatZero))) {
        At<unsigned char>(state, 0xa2) = 1;
    }
    At<unsigned char>(state, 0xa4) = 1;
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x00473220, nfs::camera::RaiseSettledFlags);
NFS_DIAGNOSTIC_CODE(0x00473220, nfs::camera::RaiseSettledFlags);
