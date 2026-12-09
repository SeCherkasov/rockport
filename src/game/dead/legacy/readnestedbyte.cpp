#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::sweep11 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007F3CF7. thiscall accessor: dereferences `self` once, then answers the
// byte at +0x84 of what it finds. The original only ever sets AL, leaving
// the top three bytes of eax as whatever the pointer's own high bits were
// -- exactly what an `unsigned char` return type reproduces.
unsigned char NFS_THISCALL ReadNestedByte_f3cf7(void* self) {
    void* const inner = *static_cast<void**>(self);
    return At<unsigned char>(inner, 0x84);
}

}  // namespace nfs::sweep11

NFS_BIND_CODE(0x007f3cf7, nfs::sweep11::ReadNestedByte_f3cf7);
NFS_DIAGNOSTIC_CODE(0x007f3cf7, nfs::sweep11::ReadNestedByte_f3cf7);
