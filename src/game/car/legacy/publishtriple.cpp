#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// PublishTriple, zPhysicsBehaviors.obj.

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

// 0x0068B9E0. Three words taken from +0x20 of the subobject at +0x84 and laid
// into the destination at +0xBC. The first two arguments are not read.
void NFS_THISCALL PublishTriple_68b9e0(const void* self, unsigned, unsigned,
                                       void* destination) {
    const void* const source = At<const void*>(self, 0x84);
    At<unsigned>(destination, 0xbc) = At<unsigned>(source, 0x20);
    At<unsigned>(destination, 0xc0) = At<unsigned>(source, 0x24);
    At<unsigned>(destination, 0xc4) = At<unsigned>(source, 0x28);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0068b9e0, nfs::car::PublishTriple_68b9e0);
NFS_DIAGNOSTIC_CODE(0x0068b9e0, nfs::car::PublishTriple_68b9e0);
