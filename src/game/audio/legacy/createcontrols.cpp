#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"

// CreateControls, zEAXSound2.obj.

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

}  // namespace

// 0x004E5770 -- thiscall, two stack words, `ret 0x8`: the control `bit`.
using Make_4f2bb0Fn = void* NFS_THISCALL(void* factory, void* owner, int bit);
// Slot +0x14 of the control: thiscall, one stack word.
using Attach_4f2bb0Fn = void NFS_THISCALL(void* self, void* owner);

// 0x004F2BB0, 103 bytes. For every bit set in the mask +0x28 (0..31) asks
// the factory +0xC (0x004E5770, with +0x10 and the bit) for a control; each
// one made is attached (its slot +0x14 with this object), counted at +0x2C
// and appended to the list headed at +0x24 (linked through +0x4).
// Thiscall, bare `ret`.
void NFS_THISCALL CreateControls_4f2bb0(void* self) {
    for (int bit = 0; bit < 32; ++bit) {
        if ((At<unsigned>(self, 0x28u) & (1u << bit)) == 0) {
            continue;
        }
        void* const control = ::nfs::CodeAt<Make_4f2bb0Fn>(0x004e5770u)(
            At<void*>(self, 0xcu), At<void*>(self, 0x10u), bit);
        if (control == nullptr) {
            continue;
        }
        Slot<Attach_4f2bb0Fn>(control, 0x14u)(control, self);
        At<int>(self, 0x2cu) = At<int>(self, 0x2cu) + 1;
        void* tail = At<void*>(self, 0x24u);
        if (tail == nullptr) {
            At<void*>(self, 0x24u) = control;
            continue;
        }
        while (At<void*>(tail, 0x4u) != nullptr) {
            tail = At<void*>(tail, 0x4u);
        }
        At<void*>(tail, 0x4u) = control;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004f2bb0, nfs::audio::CreateControls_4f2bb0);
NFS_DIAGNOSTIC_CODE(0x004f2bb0, nfs::audio::CreateControls_4f2bb0);
