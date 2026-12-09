#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NFS_THISCALL QuaternionSelfToAffine(const void* self, void* result);
}  // namespace nfs::math



// QuaternionToAffine, zCamera.obj.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}
// 0x00466AF0 nfs::math::QuaternionSelfToAffine.
using QuaternionToAffineFn = void NFS_THISCALL(const void*, void*);

}  // namespace

// 0x00471960. Turn a quaternion into an affine matrix. The original copies the
// four words into a frame slot first and hands the copy over, so a destination
// that overlaps the source is safe.
void QuaternionToAffine_471960(void* result, const void* quaternion) {
    alignas(float) unsigned char copy[16];
    At<unsigned>(copy, 0x0) = At<unsigned>(quaternion, 0x0);
    At<unsigned>(copy, 0x4) = At<unsigned>(quaternion, 0x4);
    At<unsigned>(copy, 0x8) = At<unsigned>(quaternion, 0x8);
    At<unsigned>(copy, 0xc) = At<unsigned>(quaternion, 0xc);
    ::nfs::Named<QuaternionToAffineFn>(&::nfs::math::QuaternionSelfToAffine)(copy, result);
}

}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x00471960, nfs::math::QuaternionToAffine_471960);
NFS_DIAGNOSTIC_CODE(0x00471960, nfs::math::QuaternionToAffine_471960);

#endif
