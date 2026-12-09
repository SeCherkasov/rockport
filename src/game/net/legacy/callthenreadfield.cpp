#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/win32/collidewatch.h"

namespace nfs::shape8 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The object is brought up to date and then one of its fields is the answer.
template <unsigned Target, unsigned Field>
unsigned NFS_THISCALL CallThenReadField(void* self) {
    CodeAt<void NFS_THISCALL(void*)>(Target)(self);
    return At<unsigned>(self, Field);
}

}  // namespace nfs::shape8

namespace {

NFS_BIND_CODE(0x0078cac0, nfs::shape8::CallThenReadField<0x78c9e0u, 0x958u>);
NFS_DIAGNOSTIC_CODE(0x0078cac0, nfs::shape8::CallThenReadField<0x78c9e0u, 0x958u>);
NFS_BIND_CODE(0x0078caf0, nfs::shape8::CallThenReadField<0x78c9e0u, 0x964u>);
NFS_DIAGNOSTIC_CODE(0x0078caf0, nfs::shape8::CallThenReadField<0x78c9e0u, 0x964u>);

}  // namespace
