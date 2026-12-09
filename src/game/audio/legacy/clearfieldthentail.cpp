#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape20 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A field is emptied and the rest is somebody else's business: the original
// leaves by a tail jump, so the callee takes nothing but `this`.
template <unsigned Field, unsigned Target>
void NFS_THISCALL ClearFieldThenTail(void* self) {
    At<unsigned>(self, Field) = 0u;
    CodeAt<void NFS_THISCALL(void*)>(Target)(self);
}

}  // namespace nfs::shape20

namespace {

NFS_BIND_CODE(0x004f4ca0, nfs::shape20::ClearFieldThenTail<0x44u, 0x4f4af0u>);
NFS_DIAGNOSTIC_CODE(0x004f4ca0, nfs::shape20::ClearFieldThenTail<0x44u, 0x4f4af0u>);

}  // namespace
