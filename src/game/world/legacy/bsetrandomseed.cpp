#include "core/hook.h"
#include "core/original.h"

namespace nfs::world {

// 0x00462890 -- scatter a key into the word the caller points at, and hand the
// pointer back.
//
// Three rounds and no table: exclusive-or with a constant, fold the top
// twenty-seven bits down, fold the bottom five up. The shifts are on unsigned
// values, so nothing here depends on the sign.
unsigned* bSetRandomSeed(unsigned key, unsigned* out) {
    const unsigned mixed = key ^ 0x1d872b41u;
    const unsigned folded = (mixed >> 5) ^ mixed;
    *out = (folded << 27) ^ folded ^ mixed;
    return out;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00462890, nfs::world::bSetRandomSeed);
NFS_DIAGNOSTIC_CODE(0x00462890, nfs::world::bSetRandomSeed);
