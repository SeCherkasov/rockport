#include "core/hook.h"
#include "core/original.h"

// The render connection's state setter, reached from the destructors in
// init/eventdestructors.cpp.

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// Slot 0x1C of the connection's table. The original tail-jumps there from
// a `ret 0x4` body, so the slot takes the same one word and pops it.
using State744d70Fn = void NFS_THISCALL(void* self, int value);

}  // namespace

// 0x00744D70, 14 bytes. When the word at +0x28 is at least 2 (`jl` skips),
// tail-jumps to slot 0x1C with the same object and word. Thiscall, one
// word, `ret 0x4`.
void NFS_THISCALL SetState_744d70(void* self, int value) {
    if (At<int>(self, 0x28) >= 2) {
        Slot<State744d70Fn>(self, 0x1c)(self, value);
    }
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00744d70, nfs::init::SetState_744d70);
NFS_DIAGNOSTIC_CODE(0x00744d70, nfs::init::SetState_744d70);
