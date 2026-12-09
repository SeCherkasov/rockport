#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape9 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// One more in the field, and that is also the answer.
template <unsigned Field>
unsigned NFS_THISCALL IncrementField(void* self) {
    return ++At<unsigned>(self, Field);
}

}  // namespace nfs::shape9

namespace {

NFS_BIND_CODE(0x00526360, nfs::shape9::IncrementField<0x20u>);
NFS_DIAGNOSTIC_CODE(0x00526360, nfs::shape9::IncrementField<0x20u>);

}  // namespace
