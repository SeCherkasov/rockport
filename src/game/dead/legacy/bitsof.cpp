#include "core/hook.h"
#include "core/original.h"

namespace nfs::dead {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x004024E0. Four words assigned from the argument, the last field first.
// The order is the original's and matters when the two overlap.
void* NFS_THISCALL AssignFourWords(void* self, const void* source) {
    At<unsigned>(self, 0xc) = At<unsigned>(source, 0xc);
    At<unsigned>(self, 0x0) = At<unsigned>(source, 0x0);
    At<unsigned>(self, 0x4) = At<unsigned>(source, 0x4);
    At<unsigned>(self, 0x8) = At<unsigned>(source, 0x8);
    return self;
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x004024e0, nfs::dead::AssignFourWords);
NFS_DIAGNOSTIC_CODE(0x004024e0, nfs::dead::AssignFourWords);
