#include "game/containers/pair_range.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/sim/object_lists.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// DropKeyBothWays, zSim.obj.

namespace nfs::sim {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

}  // namespace


// The half of 0x006F64D0 that is written twice over: one key taken out of one
// array of eight byte entries. The first matching entry is found here, the
// shuffling down is left to 0x006F0600, and the tail that the shuffle leaves
// behind is cut by the array's own erase.
//
// The value handed to the shuffle is a pair -- the key and a one -- built on
// the stack. Only its first word is looked at by the search above, but the
// pair is what the original passes and so it is what is passed here.
inline void DropKeyFromArray_6f64d0(void* holder, unsigned key) {

    unsigned pair[2];
    pair[0] = key;
    pair[1] = 1u;

    unsigned char* walk = At<unsigned char*>(holder, 0x04);
    unsigned char* const stop = walk + 8u * At<unsigned>(holder, 0x0c);
    while (walk != stop && At<unsigned>(walk, 0x00) != key) {
        walk += 8;
    }
    if (walk != stop) {
        walk = static_cast<unsigned char*>(::nfs::containers::PairRange::CopyExceptKey(
            walk + 8, stop, walk, pair));
    }

    unsigned char* const end =
        At<unsigned char*>(holder, 0x04) + 8u * At<unsigned>(holder, 0x0c);
    if (walk != end) {
        static_cast<ObjectEntryList*>(holder)->Erase(
            reinterpret_cast<ObjectEntry*>(walk), reinterpret_cast<ObjectEntry*>(end));
    }
}

// 0x006F64D0. The key dropped from both of the object's arrays -- the one at
// +0x50 and the one at +0x00 -- and the count at +0xA0 brought down by one.
// The end is worked out again after the shuffle rather than kept from before
// it, because the shuffle is what moved it.
void NFS_THISCALL DropKeyBothWays_6f64d0(void* self, unsigned key) {
    DropKeyFromArray_6f64d0(static_cast<unsigned char*>(self) + 0x50, key);
    DropKeyFromArray_6f64d0(self, key);
    At<int>(self, 0xa0) = At<int>(self, 0xa0) - 1;
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006f64d0, nfs::sim::DropKeyBothWays_6f64d0);
NFS_DIAGNOSTIC_CODE(0x006f64d0, nfs::sim::DropKeyBothWays_6f64d0);
