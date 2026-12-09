#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
}  // namespace

// 0x007F3D0B, 15 bytes. Clears the words at +0x0, +0x4, +0x8 and sets the
// one at +0xC to -1; eax is left 0. Thiscall, no stack words, bare `ret`.
unsigned NFS_THISCALL Reset_7f3d0b(void* self) {
    At<int>(self, 0xc) = -1;
    At<unsigned>(self, 0x0) = 0u;
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x8) = 0u;
    return 0u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007f3d0b, nfs::frontend::Reset_7f3d0b);
NFS_DIAGNOSTIC_CODE(0x007f3d0b, nfs::frontend::Reset_7f3d0b);
