#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// EitherFlagUp, EA library unit 03.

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

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007A56C0. One while either the lowest bit of the flag word or the byte at
// 0x009B9E8D stands.
int NFS_THISCALL EitherFlagUp_7a56c0(void* /*self*/) {
    const void* const holder = Global<const void*>(NFS_AT(bss_0091CF90));
    if ((At<unsigned char>(holder, 0x12c) & 0x1u) != 0u) {
        return 1;
    }
    return Global<const unsigned char>(NFS_AT(bss_009B9E8D)) != 0u ? 1 : 0;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a56c0, nfs::frontend::EitherFlagUp_7a56c0);
NFS_DIAGNOSTIC_CODE(0x007a56c0, nfs::frontend::EitherFlagUp_7a56c0);
