#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape14 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A circular list whose head node is reached through a field, walked once with
// one virtual call per node. The field is read again on every turn, as the
// original reads it: the call is free to move the list, and the sentinel has to
// be the list's head as it stands, not as it stood on entry.
template <unsigned Field, unsigned Slot>
void NFS_THISCALL CallEachInRing(void* self) {
    void* node = *reinterpret_cast<void**>(At<void*>(self, Field));
    while (node != At<void*>(self, Field)) {
        void* item = At<void*>(node, 8);
        (*reinterpret_cast<void(NFS_THISCALL**)(void*)>(
            At<unsigned char*>(item, 0) + Slot))(item);
        node = At<void*>(node, 0);
    }
}

}  // namespace nfs::shape14

namespace {

NFS_BIND_CODE(0x0067ec20, nfs::shape14::CallEachInRing<0xa0u, 0x8u>);
NFS_DIAGNOSTIC_CODE(0x0067ec20, nfs::shape14::CallEachInRing<0xa0u, 0x8u>);

}  // namespace
