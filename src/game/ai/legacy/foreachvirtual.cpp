#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape4 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A ring is walked and one virtual is called on every item in it. The head is
// read again on each turn, as in the original.
template <unsigned Head, unsigned Slot>
void NFS_THISCALL ForEachVirtual(void* self, void* arg) {
    void* node = *static_cast<void**>(At<void*>(self, Head));
    while (node != At<void*>(self, Head)) {
        void* item = At<void*>(node, 8);
        void** vtable = *reinterpret_cast<void***>(item);
        reinterpret_cast<void NFS_THISCALL (*)(void*, void*)>(
            vtable[Slot / 4u])(item, arg);
        node = *static_cast<void**>(node);
    }
}

}  // namespace nfs::shape4

namespace {

NFS_BIND_CODE(0x0042b040, nfs::shape4::ForEachVirtual<0xcu, 0x10u>);
NFS_DIAGNOSTIC_CODE(0x0042b040, nfs::shape4::ForEachVirtual<0xcu, 0x10u>);

}  // namespace
