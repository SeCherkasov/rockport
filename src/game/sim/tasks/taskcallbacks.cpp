#include "core/hook.h"
#include "core/original.h"

// Callbacks SimSystem::OnTask (0x006F0EB0) hands to the walk 0x006F0000
// over the object list at 0x0092D90C.

namespace nfs::sim {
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

// 0x006E8AC0, 9 bytes. The object's slot +0x10 (thiscall, no stack
// words), reached by a tail jump. Cdecl, one word.
using Update6e8ac0Fn = void NFS_THISCALL(void* self);

void Update_6e8ac0(void* object) {
    Slot<Update6e8ac0Fn>(object, 0x10)(object);
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006e8ac0, nfs::sim::Update_6e8ac0);
NFS_DIAGNOSTIC_CODE(0x006e8ac0, nfs::sim::Update_6e8ac0);
