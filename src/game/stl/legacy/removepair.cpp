#include "game/containers/pair_range.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::stl {

// ---------------------------------------------------------------------------
// 0x006F3D50, 0x006F3D90, 0x006F3DD0: std::remove over eight-byte pairs by
// key. The scan for the first match is inline, the key read once; the rest
// is the named PairRange compaction. The first == last after the match is
// MSVC's and cannot fire.
//
// The three compaction profiles use the same PairRange operation.
unsigned* RemovePair(unsigned* first, unsigned* last, const unsigned* value) {
    if (first == last) {
        return first;
    }
    const unsigned key = *value;
    while (*first != key) {
        first += 2;
        if (first == last) {
            return first;
        }
    }
    return static_cast<unsigned*>(::nfs::containers::PairRange::CopyExceptKey(
        first + 2, last, first, value));
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x006f3d50, nfs::stl::RemovePair);
NFS_DIAGNOSTIC_CODE(0x006f3d50, nfs::stl::RemovePair);
NFS_BIND_CODE(0x006f3d90, nfs::stl::RemovePair);
NFS_DIAGNOSTIC_CODE(0x006f3d90, nfs::stl::RemovePair);
NFS_BIND_CODE(0x006f3dd0, nfs::stl::RemovePair);
NFS_DIAGNOSTIC_CODE(0x006f3dd0, nfs::stl::RemovePair);
