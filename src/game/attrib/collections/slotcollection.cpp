#include "game/attrib/instances/attrib.h"

#include "core/hook.h"

// 0x00693E30: put a collection into one slot of an owner that keeps several,
// and record a byte next to it.
//
// The interesting part of this body is its signature, and it is not the one a
// count of `ret 0x1C` first suggests. Twenty-eight bytes of stack arguments
// here are three arguments, not seven: an index, a whole CollectionHandle
// passed by value, and a byte.
//
// Three things say so, and together they leave no other reading:
//
//   * `lea ecx,[esp+0x1c]` at 0x00693E6A takes the *address* of the second
//     argument and hands it to Attrib_HandleRelease, which takes a
//     CollectionHandle*. Nothing but a handle standing in the frame can be
//     released that way;
//   * `mov edx,DWORD PTR [esp+0x20]` at 0x00693E4D reads four bytes four bytes
//     further in -- offset 0x04 of that same handle, which is its collection
//     -- and that is exactly what is handed to Attrib_HandleSetCollection;
//   * the arithmetic fits. A handle is twenty bytes, and 4 + 20 + 4 is the
//     twenty-eight the `ret` snaps off.
//
// The release at the end is the by-value parameter being destroyed. MSVC
// destroys value parameters in the callee, which is also what the exception
// frame is there for: on a throw the handle still has to be let go. The frame
// is not reproduced (scopedreads.cpp says why) but the release is, because it
// is not bookkeeping -- it is a reference this function owns and drops.
//
// The owner keeps its handles in an array at +0x44 (`lea ecx,[esi+eax*4+0x44]`
// over `eax = index * 5`, so a stride of twenty) and one byte per slot in an
// array at +0xD8. Both are indexed by the first argument, and nothing here
// bounds it; the caller is trusted, as it is in the original.

namespace nfs::attrib {

// 0x693E30, 101 bytes, thiscall, `ret 0x1C`.
//
// The byte is stored before the release, which is the order the original uses
// (0x00693E6E against 0x00693E7D) and which matters only if a release could
// reach back into the owner -- it cannot, but the order is free to keep.
void NFS_THISCALL AdoptSlotCollection_693e30(void* self, unsigned index,
                                             CollectionHandle source,
                                             unsigned char mark) {
    CollectionHandle* const slot = reinterpret_cast<CollectionHandle*>(
        static_cast<unsigned char*>(self) + 0x44u + index * sizeof(CollectionHandle));
    HandleSetCollection(slot, source.collection);

    static_cast<unsigned char*>(self)[0xd8u + index] = mark;

    HandleRelease(&source);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00693e30, nfs::attrib::AdoptSlotCollection_693e30);
NFS_DIAGNOSTIC_CODE(0x00693e30, nfs::attrib::AdoptSlotCollection_693e30);
