#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// CopyQuadOut, zPhysics.obj.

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

// 0x00669D40. Four words taken from +0x74 out through the second pointer. The
// first stack argument is never read.
bool NFS_THISCALL CopyQuadOut_669d40(const void* self, unsigned, void* out) {
    const char* const source = static_cast<const char*>(self) + 0x74;
    At<unsigned>(out, 0x0) = At<unsigned>(source, 0x0);
    At<unsigned>(out, 0x4) = At<unsigned>(source, 0x4);
    At<unsigned>(out, 0x8) = At<unsigned>(source, 0x8);
    At<unsigned>(out, 0xc) = At<unsigned>(source, 0xc);
    return true;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00669d40, nfs::car::CopyQuadOut_669d40);
NFS_DIAGNOSTIC_CODE(0x00669d40, nfs::car::CopyQuadOut_669d40);
