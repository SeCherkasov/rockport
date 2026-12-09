#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// ArmRequest, zMain.obj.

namespace nfs::frontend {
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

// 0x00628C00. The pending request armed: its kind, its payload and the row the
// flag names. A kind that is neither one nor three leaves the row alone.
void NFS_THISCALL ArmRequest(void* self, unsigned kind, unsigned payload,
                             unsigned char flag) {
    At<unsigned char>(self, 0x183c) = 1;
    At<unsigned>(self, 0x1840) = kind;
    At<unsigned>(self, 0x1848) = payload;
    if (kind == 1u) {
        At<unsigned>(self, 0x1844) = flag == 0 ? 1u : 0u;
        return;
    }
    if (kind == 3u) {
        At<unsigned>(self, 0x1844) = flag != 0 ? 2u : 3u;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00628c00, nfs::frontend::ArmRequest);
NFS_DIAGNOSTIC_CODE(0x00628c00, nfs::frontend::ArmRequest);
