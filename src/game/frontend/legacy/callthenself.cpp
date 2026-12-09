#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape20 {

// The argument becomes the callee's `this`.
template <unsigned Target>
void NFS_STDCALL ForwardAsThis(void* self) {
    CodeAt<void NFS_THISCALL(void*)>(Target)(self);
}

// A part of the object stands in for it. Whether the callee takes an argument
// of its own is not a matter of taste: it is what its `ret` says, and the two
// spellings below are the two answers.
template <unsigned Field, unsigned Target>
void NFS_THISCALL TailAtField(void* self) {
    CodeAt<void NFS_THISCALL(void*)>(Target)(
        static_cast<unsigned char*>(self) + Field);
}

// The argument is taken and dropped; the original reads only `this`.
template <unsigned Target>
void* NFS_THISCALL CallThenSelf(void* self, unsigned) {
    CodeAt<void NFS_THISCALL(void*)>(Target)(self);
    return self;
}

}  // namespace nfs::shape20

namespace {

NFS_BIND_CODE(0x00516690, nfs::shape20::ForwardAsThis<0x5b0040u>);
NFS_DIAGNOSTIC_CODE(0x00516690, nfs::shape20::ForwardAsThis<0x5b0040u>);

NFS_BIND_CODE(0x005263a0, nfs::shape20::TailAtField<0x4u, 0x7ec1c8u>);
NFS_DIAGNOSTIC_CODE(0x005263a0, nfs::shape20::TailAtField<0x4u, 0x7ec1c8u>);

NFS_BIND_CODE(0x0058ee20, nfs::shape20::CallThenSelf<0x57dea0u>);
NFS_DIAGNOSTIC_CODE(0x0058ee20, nfs::shape20::CallThenSelf<0x57dea0u>);
NFS_BIND_CODE(0x0058f150, nfs::shape20::CallThenSelf<0x57e110u>);
NFS_DIAGNOSTIC_CODE(0x0058f150, nfs::shape20::CallThenSelf<0x57e110u>);

}  // namespace
