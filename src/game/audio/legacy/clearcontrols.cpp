#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// ClearControls, zEAXSound2.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using PlainFn = void NFS_THISCALL(void* self);
// Slot 0 of a vtable: the scalar deleting destructor, `ret 0x4`.
using DeleteFn = void NFS_THISCALL(void* self, int flags);

}  // namespace

// 0x004D96E0, 56 bytes. Shared by thirteen vtable slots: clears +0x18 and
// +0x14, then for every control from +0x10 (next at +0x4, read before the
// control dies) runs slot +0x1C and the deleting destructor with 1; at the
// end +0x10 and +0x14 are zero. Thiscall, bare `ret`.
void NFS_THISCALL ClearControls_4d96e0(void* self) {
    void* control = At<void*>(self, 0x10u);
    At<unsigned char>(self, 0x18u) = 0;
    At<unsigned>(self, 0x14u) = 0;
    while (control != nullptr) {
        void* const next = At<void*>(control, 0x4u);
        Slot<PlainFn>(control, 0x1cu)(control);
        Slot<DeleteFn>(control, 0x0u)(control, 1);
        control = next;
    }
    At<void*>(self, 0x10u) = nullptr;
    At<unsigned>(self, 0x14u) = 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004d96e0, nfs::audio::ClearControls_4d96e0);
NFS_DIAGNOSTIC_CODE(0x004d96e0, nfs::audio::ClearControls_4d96e0);
