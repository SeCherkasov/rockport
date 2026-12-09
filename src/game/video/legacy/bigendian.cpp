#include "core/hook.h"
#include "core/original.h"

// One reader, and the whole of it is the byte order. Chunk headers in the
// containers this subsystem walks are big-endian, and the machine is not, so
// every field in them comes through here.

namespace nfs::video {

// 0x007F774F. cdecl, two stack arguments, bare `ret`.
//
// One to four bytes, most significant first. The original writes each width
// out as its own straight-line case rather than as a loop -- two of them share
// the tail that shifts the accumulator once more and folds in the last byte --
// and answers zero for any other count.
//
// The two-byte case is assembled as `ch` and `cl` of a cleared register, which
// is the same number as a shift and an or; it is written here as the number.
unsigned ReadBigEndian_7f774f(const unsigned char* source, unsigned count) {
    if (count == 1u) {
        return source[0];
    }
    if (count == 2u) {
        return (static_cast<unsigned>(source[0]) << 8) | source[1];
    }
    if (count == 3u) {
        return ((static_cast<unsigned>(source[0]) << 8) | source[1]) << 8 |
               source[2];
    }
    if (count == 4u) {
        return ((((static_cast<unsigned>(source[0]) << 8) | source[1]) << 8) |
                source[2])
                   << 8 |
               source[3];
    }
    return 0u;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007f774f, nfs::video::ReadBigEndian_7f774f);
NFS_DIAGNOSTIC_CODE(0x007f774f, nfs::video::ReadBigEndian_7f774f);
