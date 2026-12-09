#include "core/hook.h"
#include "core/original.h"

// A 64-way bucket of a word: the word plus its shifts by 6 and by 12,
// masked to six bits. No reference to it is left in the image; placed with
// the hashes by content (its next neighbour 0x0045CA60 is bCalculateCrc32).

namespace nfs::hash {

// 0x0045CA40, 22 bytes. Answers (value + (value >> 12) + (value >> 6)) &
// 0x3F, logical shifts. Cdecl, bare `ret`.
unsigned Bucket64_45ca40(unsigned value) {
    return ((value >> 6) + ((value >> 12) + value)) & 0x3fu;
}

}  // namespace nfs::hash

NFS_BIND_CODE(0x0045ca40, nfs::hash::Bucket64_45ca40);
NFS_DIAGNOSTIC_CODE(0x0045ca40, nfs::hash::Bucket64_45ca40);
