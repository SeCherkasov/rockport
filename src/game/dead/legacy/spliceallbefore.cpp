#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// SpliceAllBefore, zBWare.obj.

namespace nfs::dead {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x0045D3D0 and 0x0045D400 after it. A whole list moved into another and left
// empty behind: nodes carry their next at +0x00 and their prev at +0x04, and an
// empty list is the head pointing at itself. The first splices the run in front
// of us, the second behind; the original loads the far end of the run before it
// asks whether the run is empty at all, and that order is kept.
void* NFS_THISCALL SpliceAllBefore_45d3d0(void* self, void* source) {
    void* const first = At<void*>(source, 0x0);
    void* const last = At<void*>(source, 0x4);
    if (first == source) {
        return source;
    }
    void* const before = At<void*>(self, 0x4);
    At<void*>(last, 0x0) = self;
    At<void*>(first, 0x4) = before;
    At<void*>(before, 0x0) = first;
    At<void*>(self, 0x4) = last;
    At<void*>(source, 0x0) = source;
    At<void*>(source, 0x4) = source;
    return source;
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x0045d3d0, nfs::dead::SpliceAllBefore_45d3d0);
NFS_DIAGNOSTIC_CODE(0x0045d3d0, nfs::dead::SpliceAllBefore_45d3d0);
