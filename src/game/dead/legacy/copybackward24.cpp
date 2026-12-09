#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/opaque.h"
#include <cstdarg>

namespace nfs::sweep12 {

// 0x006CEB80, cdecl. `std::copy_backward` over 0x18-byte elements: walks
// `[begin,end)` from the top down, mirroring the shrink onto a range ending
// at `destEnd`, one dword at a time in the same read-then-store order the
// original uses (safe under overlap exactly because it never reads ahead of
// what it is about to overwrite).
void CopyBackward24_ceb80(void* begin, void* end, void* destEnd) {
    auto* src = static_cast<unsigned char*>(end);
    auto* dst = static_cast<unsigned char*>(destEnd);
    auto* const stop = static_cast<unsigned char*>(begin);
    if (src == stop) return;
    do {
        src -= 0x18;
        dst -= 0x18;
        *reinterpret_cast<unsigned*>(dst + 0x00) =
            *reinterpret_cast<unsigned*>(src + 0x00);
        *reinterpret_cast<unsigned*>(dst + 0x04) =
            *reinterpret_cast<unsigned*>(src + 0x04);
        *reinterpret_cast<unsigned*>(dst + 0x08) =
            *reinterpret_cast<unsigned*>(src + 0x08);
        *reinterpret_cast<unsigned*>(dst + 0x0c) =
            *reinterpret_cast<unsigned*>(src + 0x0c);
        *reinterpret_cast<unsigned*>(dst + 0x10) =
            *reinterpret_cast<unsigned*>(src + 0x10);
        *reinterpret_cast<unsigned*>(dst + 0x14) =
            *reinterpret_cast<unsigned*>(src + 0x14);
    } while (src != stop);
}

}  // namespace nfs::sweep12

NFS_BIND_CODE(0x006ceb80, nfs::sweep12::CopyBackward24_ceb80);
NFS_DIAGNOSTIC_CODE(0x006ceb80, nfs::sweep12::CopyBackward24_ceb80);
