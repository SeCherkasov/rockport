#include <cstring>
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// SetOwned, zSim.obj.

namespace nfs::frontend {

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

// 0x007A4AC0, 47 bytes. Replaces the owned object at +0x1C0: the old one,
// when there is one, is destroyed through its slot 0 (thiscall, flag 1,
// the deleting destructor) before the argument is stored. thiscall,
// ret 0x4.
using Delete7a4ac0Fn = void* NFS_THISCALL(void* self, unsigned flags);

void NFS_THISCALL SetOwned_7a4ac0(void* self, void* owned) {
    void* const old = At<void*>(self, 0x1c0);
    if (old != nullptr) {
        Slot<Delete7a4ac0Fn>(old, 0x0)(old, 1u);
    }
    At<void*>(self, 0x1c0) = owned;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a4ac0, nfs::frontend::SetOwned_7a4ac0);
NFS_DIAGNOSTIC_CODE(0x007a4ac0, nfs::frontend::SetOwned_7a4ac0);
