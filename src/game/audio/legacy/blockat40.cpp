#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {

namespace detail {

inline char* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<char*>(self) + offset;
}

}  // namespace detail

// 0x004B1D60. The block at +0x40, its size reported through an optional
// out-parameter. Sixty-four bytes, as an immediate.
void* NFS_THISCALL BlockAt40_4b1d60(void* self, unsigned* size) {
    if (size != nullptr) {
        *size = 0x40u;
    }
    return detail::Bytes(self, 0x40);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b1d60, nfs::audio::BlockAt40_4b1d60);
NFS_DIAGNOSTIC_CODE(0x004b1d60, nfs::audio::BlockAt40_4b1d60);
