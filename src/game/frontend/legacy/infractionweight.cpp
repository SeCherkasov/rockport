#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/frontend/original_data/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle* self);
}  // namespace nfs::attrib



// 0x00581CB0, 704 bytes. What the eight infraction counters of an object are
// worth, added up.
//
// thiscall with nothing on the stack and a bare `ret`; the answer is the sum,
// in eax. screenleaves.cpp already reaches this address with exactly that
// signature.
//
// `this` is sixteen bytes: eight unsigned shorts, and the body says which is
// which by the name it looks each one up under.
//
//   +0x00 speeding          +0x08 hit_and_run
//   +0x02 racing            +0x0A damage
//   +0x04 reckless_driving  +0x0C resisting_arrest
//   +0x06 assault           +0x0E off_road
//
// Each name is hashed at 0x00454640 and bound through 0x00580660, which looks
// the collection up in the class 0x2870DE90 -- "infractions" -- and leaves the
// handle standing on the block of zeros when there is no such collection. What
// weighs the counter is the first word of the record the handle points at, and
// it is taken only where the handle found a real collection: the original tests
// the handle's `collection` at +0x04, not its `base`.
//
// Two things about the arithmetic are the original's and are kept:
//
//   the guard at the top adds all eight counters as SIXTEEN-bit values and asks
//   whether that sum is nought. It is `mov ax,[edi+0xa]` and seven `add ax`,
//   and the branch reads the zero flag of the last of them, so a set of
//   counters that wraps to nought in sixteen bits leaves through the same door
//   as a set of counters that are all nought;
//
//   the weight is multiplied in signed thirty-two bits against a counter that
//   arrives zero-extended (`movzx`, then `imul r32,[mem]`).
//
// The eight handles all stand open until the end and are released in the
// reverse of the order they were opened in, which is what the original does at
// 0x00581ECE..0x00581F52.
//
// The exception frame of the original is not reproduced, the way
// attrib/bind.cpp does not reproduce the frames of the binds this body calls.
// Its writes of the trylevel word go with it.

namespace nfs::frontend {
namespace {

using Handle = ::nfs::attrib::CollectionHandle;

// 0x00580660 -- thiscall, twelve bytes of stack arguments, `ret 0xC`. Ours
// since attrib/bind.cpp, where it stands as
// nfs::attrib::HandleBindByKey<Lookup_580660>; hence CodeAt.
using BindFn = Handle* NFS_THISCALL(Handle* self, unsigned key, unsigned third,
                                    void* fourth);

// 0x00454640 bStringHash -- cdecl, one word, bare `ret`. Ours since
// core/hash.cpp, hence CodeAt.
using HashFn = unsigned(const char* text);

// 0x0045A430 Attrib_HandleRelease -- thiscall, no stack arguments, bare `ret`.
// Ours since attrib/handle.cpp, hence CodeAt.
using ReleaseFn = void NFS_THISCALL(Handle* self);

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// One counter: bind the handle to the named infraction, and where that name is
// a collection the game knows, add the counter times the record's first word.
void Weigh(Handle* handle, unsigned name, unsigned short count,
           unsigned* total) {
    ::nfs::CodeAt<BindFn>(0x00580660u)(
        handle, ::nfs::Named<HashFn>(&::nfs::HashString)(Text(name)), 0u, nullptr);
    if (handle->collection != nullptr) {
        *total += static_cast<unsigned>(
            static_cast<int>(static_cast<unsigned>(count)) *
            *reinterpret_cast<const int*>(handle->base));
    }
}

}  // namespace

// 0x00581CB0.
unsigned NFS_THISCALL WeighInfractions_581cb0(void* self) {
    const unsigned short* const counts =
        static_cast<const unsigned short*>(self);

    // Sixteen bits wide, in the original's own order.
    const unsigned short present = static_cast<unsigned short>(
        counts[5] + counts[4] + counts[3] + counts[2] + counts[1] + counts[6] +
        counts[0] + counts[7]);
    if (present == 0) {
        return 0;
    }

    unsigned total = 0;

    Handle assault;
    Handle damage;
    Handle hitAndRun;
    Handle offRoad;
    Handle racing;
    Handle reckless;
    Handle resisting;
    Handle speeding;

    Weigh(&assault, NFS_AT(rdata_008A1294), counts[3], &total);    // "assault"
    Weigh(&damage, NFS_AT(rdata_008A128C), counts[5], &total);     // "damage"
    Weigh(&hitAndRun, NFS_AT(rdata_008A1280), counts[4], &total);  // "hit_and_run"
    Weigh(&offRoad, NFS_AT(rdata_008A1274), counts[7], &total);    // "off_road"
    Weigh(&racing, NFS_AT(rdata_008A126C), counts[1], &total);     // "racing"
    Weigh(&reckless, NFS_AT(rdata_008A1258), counts[2], &total);   // "reckless_driving"
    Weigh(&resisting, NFS_AT(rdata_008A1244), counts[6], &total);  // "resisting_arrest"
    Weigh(&speeding, NFS_AT(rdata_008A1238), counts[0], &total);   // "speeding"

    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&speeding);
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&resisting);
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&reckless);
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&racing);
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&offRoad);
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&hitAndRun);
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&damage);
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&assault);

    return total;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00581cb0, nfs::frontend::WeighInfractions_581cb0);
NFS_DIAGNOSTIC_CODE(0x00581cb0, nfs::frontend::WeighInfractions_581cb0);
