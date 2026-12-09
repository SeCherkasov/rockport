#include "game/attrib/collections/collection_handle.h"
#include "game/race/racers/racer_info.h"
#include "game/sim/clock.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/hash.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/chunk.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/pools/objpool.h"
#include "game/string/string.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::attrib {
}  // namespace nfs::attrib




namespace nfs::sweep27 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// ---------------------------------------------------------------------------
// The racer record.

// 0x005E31D0. Whether `self` sorts before `other` in the standings, decided by
// the first class of racer the two have in common. The polarity is not the
// same in every arm, and it is read out of the bytes rather than out of the
// sense of the thing:
//
//   +0x21  finished       -- the LARGER elapsed time wins
//   +0x1C, +0x1E, +0x1D   -- the LARGER rank wins (the answer is `other`'s)
//   +0x190                -- the LARGER +0x18 wins
//   otherwise             -- the SMALLER +0x18 wins, after the signed +0x28
//
// The three rank arms call 0x00565F20 on `self` first and hold the answer in a
// stack slot, then call it on `other`: the order matters if it has an effect.
bool NFS_THISCALL Precedes_5e31d0(void* self, void* other) {
    return static_cast<race::RacerInfo*>(self)->Precedes(
        static_cast<race::RacerInfo*>(other));
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using HashStringFn = decltype(::nfs::HashString);

// 0x005E3EC0. Walk the same record array looking for the chunk whose exported
// collection carries `key`. Each record starts with a chunk image; every export
// of it typed "Attrib::CollectionLoadData" -- the string at 0x00893D20, hashed
// afresh on every record the way the original does it -- is asked for its
// collection key. The record's own address comes back, not the collection's.
void* NFS_THISCALL Attrib_FindChunkByCollectionKey(void* self, unsigned key) {
    if (At<unsigned>(self, 0x20) == 0) {
        return nullptr;
    }
    unsigned index = 0;
    unsigned offset = 0;
    do {
        unsigned char* const record = At<unsigned char*>(self, 0x24) + offset;
        attrib::ChunkImage* const image = At<attrib::ChunkImage*>(record, 0);
        if (image != nullptr) {
            const unsigned exports = attrib::ExportCount(image);
            const unsigned load_data =
                ::nfs::Named<HashStringFn>(&::nfs::HashString)(reinterpret_cast<const char*>(
                    NFS_AT(rdata_00893D20)));
            for (unsigned i = 0; i < exports; ++i) {
                if (attrib::ExportTypeKey(image, i) != load_data) {
                    continue;
                }
                void* const object = attrib::ExportObject(image, i);
                if (object == nullptr) {
                    continue;
                }
                if (attrib::Collection::Key(
                        static_cast<const attrib::Collection*>(object)) == key) {
                    return record;
                }
            }
        }
        ++index;
        offset += 0x40;
    } while (index < At<unsigned>(self, 0x20));
    return nullptr;
}

}  // namespace nfs::sweep27

NFS_BIND_CODE(0x005e31d0, nfs::sweep27::Precedes_5e31d0);
NFS_DIAGNOSTIC_CODE(0x005e31d0, nfs::sweep27::Precedes_5e31d0);
NFS_BIND_CODE(0x005e3ec0, nfs::sweep27::Attrib_FindChunkByCollectionKey);
NFS_DIAGNOSTIC_CODE(0x005e3ec0, nfs::sweep27::Attrib_FindChunkByCollectionKey);
