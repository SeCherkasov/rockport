#include "game/memory/allocation/car_allocation_relocation.h"
#include "platform/debug_break.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.


// eStreamPackLoader (zEcstasy.obj): moving one entry's data during a
// defragmentation; belongs next to render/estreampackloader.cpp.

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0045CD20: `int3; ret`, the debug break; reads no register.
// The loader's callbacks +0x4 (load) and +0x8 (unload): cdecl, three
// stack words.
using Notify5010f0Fn = void(unsigned data, void* entry, void* pack);

// 0x005010F0, 161 bytes. Moves the data block `block` if an entry of a
// loaded pack holds it. The ring of packs at +0x18 is walked; in each, the
// entries (+0x24, 0x18 bytes apiece, count +0x28 read afresh per step) are
// searched for data (+0x14) equal to `block`. None found: false. Found: a
// pack with +0x2C set trips the debug break; the unload callback +0x8 is
// told about the data rounded up to the alignment +0x0, the block is moved
// (CarAllocationRelocation) into the entry's +0x14, and the load callback
// +0x4 is told about the new data rounded the same way (the alignment read
// again). The pack is unlinked and put at the head of the ring, and the
// answer is true. Only al is written. Thiscall, `ret 0x4`.
bool NFS_THISCALL MoveEntry_5010f0(void* self, unsigned block) {
    unsigned char* const ring = static_cast<unsigned char*>(self) + 0x18;
    unsigned char* pack = At<unsigned char*>(ring, 0x0);
    unsigned char* entry = nullptr;
    for (;;) {
        if (pack == ring) {
            return false;
        }
        if (At<int>(pack, 0x28) > 0) {
            entry = At<unsigned char*>(pack, 0x24);
            int index = 0;
            do {
                if (At<unsigned>(entry, 0x14) == block) {
                    goto found;
                }
                ++index;
                entry += 0x18;
            } while (index < At<int>(pack, 0x28));
        }
        pack = At<unsigned char*>(pack, 0x0);
    }
found:
    if (At<unsigned>(pack, 0x2c) != 0) {
        ::nfs::platform::BreakIntoDebugger();
    }
    const unsigned before = At<unsigned>(self, 0x0) - 1;
    At<Notify5010f0Fn*>(self, 0x8)((At<unsigned>(entry, 0x14) + before) &
                                       ~before,
                                   entry, pack);
    const unsigned moved = reinterpret_cast<unsigned>(::nfs::memory::CarAllocationRelocation::Relocate(
        reinterpret_cast<void*>(block)));
    At<unsigned>(entry, 0x14) = moved;
    const unsigned after = At<unsigned>(self, 0x0) - 1;
    At<Notify5010f0Fn*>(self, 0x4)((moved + after) & ~after, entry, pack);
    unsigned char* const next = At<unsigned char*>(pack, 0x0);
    unsigned char* const prev = At<unsigned char*>(pack, 0x4);
    At<unsigned char*>(prev, 0x0) = next;
    At<unsigned char*>(next, 0x4) = prev;
    unsigned char* const first = At<unsigned char*>(ring, 0x0);
    At<unsigned char*>(ring, 0x0) = pack;
    At<unsigned char*>(first, 0x4) = pack;
    At<unsigned char*>(pack, 0x4) = ring;
    At<unsigned char*>(pack, 0x0) = first;
    return true;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x005010f0, nfs::render::MoveEntry_5010f0);
NFS_DIAGNOSTIC_CODE(0x005010f0, nfs::render::MoveEntry_5010f0);
