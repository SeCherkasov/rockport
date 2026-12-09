#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape9 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A half-word out of the object the field points at. The original writes only
// `ax` and leaves the top half of the register holding part of the pointer it
// came from, so the callers can be reading no more than the half-word -- which
// is what the return type says.
template <unsigned Field, unsigned Offset>
unsigned short NFS_THISCALL ReadWordOfField(void* self) {
    return *reinterpret_cast<unsigned short*>(At<unsigned char*>(self, Field)
                                              + Offset);
}

}  // namespace nfs::shape9

namespace {

NFS_BIND_CODE(0x00494720, nfs::shape9::ReadWordOfField<0xcu, 0x2u>);
NFS_DIAGNOSTIC_CODE(0x00494720, nfs::shape9::ReadWordOfField<0xcu, 0x2u>);
NFS_BIND_CODE(0x00498f00, nfs::shape9::ReadWordOfField<0xcu, 0x2u>);
NFS_DIAGNOSTIC_CODE(0x00498f00, nfs::shape9::ReadWordOfField<0xcu, 0x2u>);

}  // namespace
