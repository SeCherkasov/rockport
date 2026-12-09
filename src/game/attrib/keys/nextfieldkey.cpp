#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"

// The key of the field that follows a given one in a class's description.
//
// A class carries its field descriptions in an array sorted by key -- that is
// what the binary search at 0x00456780 rests on -- so "the next key" is the
// key of the entry one past where a lower_bound for this key lands. Running
// off the end answers nought, which is how the walk that uses this knows to
// stop.
//
// The class is reached the way the whole of this band reaches it: through the
// self-pointer at +0x08 rather than through `this` directly. Its neighbour
// 0x00457380, the field lookup, opens with the very same `mov eax,[ecx+0x8]`.
// The original loads it twice -- once before the search at 0x004573CF and
// again after it at 0x004573EC -- and both loads are written out, because the
// search is a call and nothing here says the field survives it.
//
// The key is copied into a slot of this frame at 0x004573CB before the search,
// because lower_bound takes the address of what it compares against; the
// fourth argument is MSVC's difference_type* and is never read.
//
// Convention: `this` in ecx, one stack argument, `ret 0x4`. The index is
// compared with `jae` at 0x004573FE, so it is unsigned, and a class with no
// fields at all answers nought without touching the array.

namespace nfs::attrib {
unsigned NFS_THISCALL ClassNextFieldKey(Class* self, unsigned key) {
    return self->NextFieldKey(key);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x004573c0, nfs::attrib::ClassNextFieldKey);
NFS_DIAGNOSTIC_CODE(0x004573c0, nfs::attrib::ClassNextFieldKey);
