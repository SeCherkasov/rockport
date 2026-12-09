#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape9 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace


// Whether the field holds anything.
template <unsigned Field>
unsigned NFS_THISCALL FieldIsSet(void* self) {
    return At<unsigned>(self, Field) != 0u ? 1u : 0u;
}

}  // namespace nfs::shape9

namespace {

NFS_BIND_CODE(0x00411060, nfs::shape9::FieldIsSet<0x1cu>);
NFS_DIAGNOSTIC_CODE(0x00411060, nfs::shape9::FieldIsSet<0x1cu>);

}  // namespace
