#include "core/fill.h"
#include "core/hook.h"
#include "core/preserve.h"

// A fixed-length text copy among the HTTP fetch helpers (0x00863140 to
// 0x00863260). No caller is seen in the image. Belongs next to
// net/httpfilltail.cpp.

namespace nfs::net {
namespace {

// 0x00863110, 45 bytes. Copies size - 1 bytes of `source` into
// `destination`, whatever they hold (no stop at a terminator), and ends the
// copy with a zero. A null source or a size below 2 leaves only the zero at
// destination[0]. eax on the way out is the end of the copy (destination +
// size - 1), or 0 when nothing was copied. The source in ecx and the
// destination in esi, both read unwritten; the size on the stack; cdecl,
// bare `ret`.
char* CopyBoundedBody_863110(const char* source, char* destination,
                             int size) {
    if (source == nullptr) {
        destination[0] = 0;
        return nullptr;
    }
    const int count = size - 1;
    if (count <= 0) {
        destination[0] = 0;
        return nullptr;
    }
    ::nfs::CopyBytes(destination, source, static_cast<unsigned>(count));
    destination[count] = 0;
    return destination + count;
}

}  // namespace

NFS_TAKE_ECX_ESI_CDECL_R(1, char*, CopyBounded_863110,
                         ([[maybe_unused]] int size), CopyBoundedBody_863110)

}  // namespace nfs::net

NFS_BIND_CODE(0x00863110, nfs::net::CopyBounded_863110);
NFS_DIAGNOSTIC_CODE(0x00863110, nfs::net::CopyBounded_863110);
