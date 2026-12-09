#include "core/hook.h"
#include "core/original.h"

// ForwardToTarget, zSim.obj.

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

// 0x006E9D00, 40 bytes, in four vtables. thiscall, `ret 0x4`. The object at
// +0x44 answers a target through its slot +0x54, and the target is given the
// word through its slot +0x5C; true only when both were there.
bool NFS_THISCALL ForwardToTarget_6e9d00(void* self, unsigned word) {
    using TargetFn = void* NFS_THISCALL(void*);
    using TakeFn = void NFS_THISCALL(void*, unsigned);
    void* const owner = At<void*>(self, 0x44);
    if (owner == nullptr) {
        return false;
    }
    void* const target = Slot<TargetFn>(owner, 0x54)(owner);
    if (target == nullptr) {
        return false;
    }
    Slot<TakeFn>(target, 0x5c)(target, word);
    return true;
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006e9d00, nfs::sim::ForwardToTarget_6e9d00);
NFS_DIAGNOSTIC_CODE(0x006e9d00, nfs::sim::ForwardToTarget_6e9d00);
