#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// CopyQuadIntoHeld, zPhysicsBehaviors.obj.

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

// 0x0069A0C0. Four words into the block the object holds two indirections out.
void NFS_THISCALL CopyQuadIntoHeld_69a0c0(const void* self, const void* source) {
    void* const target = At<void*>(At<const void*>(self, 0x18), 0x0);
    At<unsigned>(target, 0x0) = At<unsigned>(source, 0x0);
    At<unsigned>(target, 0x4) = At<unsigned>(source, 0x4);
    At<unsigned>(target, 0x8) = At<unsigned>(source, 0x8);
    At<unsigned>(target, 0xc) = At<unsigned>(source, 0xc);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069a0c0, nfs::car::CopyQuadIntoHeld_69a0c0);
NFS_DIAGNOSTIC_CODE(0x0069a0c0, nfs::car::CopyQuadIntoHeld_69a0c0);
