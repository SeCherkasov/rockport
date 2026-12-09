#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape20 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The argument goes first and a part of the object second.
template <unsigned Field, unsigned Target>
void NFS_THISCALL CallWithFieldPtr(void* self, void* value) {
    CodeAt<void(void*, void*)>(Target)(
        value, static_cast<unsigned char*>(self) + Field);
}

template <unsigned Target>
void* NFS_THISCALL CallSelfAndArg(void* self, void* value) {
    CodeAt<void(void*, void*)>(Target)(self, value);
    return self;
}

template <unsigned Field, unsigned Target>
void NFS_THISCALL TailFieldIfSet(void* self) {
    void* const value = At<void*>(self, Field);
    if (value != nullptr) {
        CodeAt<void NFS_THISCALL(void*)>(Target)(value);
    }
}

}  // namespace nfs::shape20

namespace {

NFS_BIND_CODE(0x00739400, nfs::shape20::CallWithFieldPtr<0x330u, 0x444fe0u>);
NFS_DIAGNOSTIC_CODE(0x00739400, nfs::shape20::CallWithFieldPtr<0x330u, 0x444fe0u>);
NFS_BIND_CODE(0x00732280, nfs::shape20::CallSelfAndArg<0x45efa0u>);
NFS_DIAGNOSTIC_CODE(0x00732280, nfs::shape20::CallSelfAndArg<0x45efa0u>);
NFS_BIND_CODE(0x00738c30, nfs::shape20::TailFieldIfSet<0x8u, 0x4ff180u>);
NFS_DIAGNOSTIC_CODE(0x00738c30, nfs::shape20::TailFieldIfSet<0x8u, 0x4ff180u>);

}  // namespace
