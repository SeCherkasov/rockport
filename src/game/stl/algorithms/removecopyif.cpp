#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"

// RemoveCopyIf, zSpeech.obj.

namespace nfs::stl {
// ---------------------------------------------------------------------------
// 0x00706AD0 and its twin 0x00706B60, 76 bytes each. cdecl, bare `ret`.
// std::remove_copy_if over an array of pointers: each element the
// predicate refuses is copied on at `dest`; the end of the copy goes to
// `*out`, and the answer is `out`.
void** RemoveCopyIf_706ad0(void** out, void** first, void** last,
                           void** dest, bool (*accept)(void* element)) {
    for (; first != last; ++first) {
        if (!accept(*first)) {
            *dest++ = *first;
        }
    }
    *out = dest;
    return out;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00706ad0, nfs::stl::RemoveCopyIf_706ad0);
NFS_DIAGNOSTIC_CODE(0x00706ad0, nfs::stl::RemoveCopyIf_706ad0);
NFS_BIND_CODE(0x00706b60, nfs::stl::RemoveCopyIf_706ad0);
NFS_DIAGNOSTIC_CODE(0x00706b60, nfs::stl::RemoveCopyIf_706ad0);
