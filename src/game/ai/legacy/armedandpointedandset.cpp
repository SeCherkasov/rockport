#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// ArmedAndPointedAndSet, zAI.obj.

namespace nfs::ai {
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

// 0x00404690. Armed, pointed at something, and the byte at +0x60 raised.
int NFS_THISCALL ArmedAndPointedAndSet(void* self) {
    if (At<unsigned char>(self, 0x55) == 0) return 0;
    if (At<void*>(self, 0x5c) == nullptr) return 0;
    if (At<unsigned char>(self, 0x60) == 0) return 0;
    return 1;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00404690, nfs::ai::ArmedAndPointedAndSet);
NFS_DIAGNOSTIC_CODE(0x00404690, nfs::ai::ArmedAndPointedAndSet);
