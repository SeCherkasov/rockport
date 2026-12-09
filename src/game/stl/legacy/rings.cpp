#include "core/hook.h"
#include "core/original.h"

// Position lookup in a sentinel ring.

namespace nfs::stl {
namespace {

template <class T>
T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// Walks the ring whose sentinel is the object itself, counting as it goes, and
// answers with the one-based position of the node it was given.
//
// Two answers come out of the same `ret`, and which one it is depends on the
// argument. A null argument never matches any node, so the walk runs the whole
// ring and the count falls out as the size. A node that is not in this ring
// runs the whole ring too, and then the count is thrown away and zero comes
// back. So: position if found, size if asked for null, zero otherwise.
unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node) {
    const void* current = At<const void*>(self, 0);
    unsigned position = 0;
    while (current != self) {
        ++position;
        if (current == node) {
            return position;
        }
        current = At<const void*>(current, 0);
    }
    return node == nullptr ? position : 0u;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0045d3a0, nfs::stl::RingPositionOf);
NFS_DIAGNOSTIC_CODE(0x0045d3a0, nfs::stl::RingPositionOf);
