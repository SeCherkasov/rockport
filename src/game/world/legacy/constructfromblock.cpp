#include "core/field.h"
#include "game/math/vectors/vector_constants.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// ConstructFromBlock, zWorld2.obj.

namespace nfs::world {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00762380. Four words taken off the block at 0x008A2FD0.
void* NFS_THISCALL ConstructFromBlock_762380(void* self) {
    At<unsigned>(self, 0x0) = ::nfs::math::vectorConstants.identityQuaternion[0];
    At<unsigned>(self, 0x4) = ::nfs::math::vectorConstants.identityQuaternion[1];
    At<unsigned>(self, 0x8) = ::nfs::math::vectorConstants.identityQuaternion[2];
    At<unsigned>(self, 0xc) = ::nfs::math::vectorConstants.identityQuaternion[3];
    return self;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00762380, nfs::world::ConstructFromBlock_762380);
NFS_DIAGNOSTIC_CODE(0x00762380, nfs::world::ConstructFromBlock_762380);
