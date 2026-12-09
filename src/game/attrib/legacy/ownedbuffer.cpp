#include "core/hook.h"
#include "core/original.h"

// A buffer that remembers the allocator it came from.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00452640, 52 bytes. Nothing in the image refers to it. With data at
// +0x0, hands it back through slot 0x0 of the allocator held at +0x4
// (thiscall, three stack words popped by the callee: the argument, the
// data, the size at +0xC); then +0xC, +0x0 and +0x4 are cleared.
// Thiscall (self, first), `ret 0x4`.
using Release452640Fn = void NFS_THISCALL(void* allocator, unsigned first,
                                          void* data, unsigned size);

void NFS_THISCALL Release_452640(void* self, unsigned first) {
    void* const data = At<void*>(self, 0x0);
    if (data != nullptr) {
        void* const allocator = At<void*>(self, 0x4);
        Slot<Release452640Fn>(allocator, 0x0)(allocator, first, data,
                                              At<unsigned>(self, 0xc));
    }
    At<unsigned>(self, 0xc) = 0u;
    At<void*>(self, 0x0) = nullptr;
    At<void*>(self, 0x4) = nullptr;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00452640, nfs::attrib::Release_452640);
NFS_DIAGNOSTIC_CODE(0x00452640, nfs::attrib::Release_452640);
