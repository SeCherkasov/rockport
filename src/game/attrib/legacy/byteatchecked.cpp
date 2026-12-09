#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {

struct Array;
unsigned NFS_THISCALL ArrayGetCount(const Array* array);
void* DefaultValuePtr(unsigned);
void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);

}  // namespace nfs::attrib

namespace nfs::shape18 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ArrayGetCountFn = decltype(::nfs::attrib::ArrayGetCount);

// An indexed read of an array of bytes, with a stand-in rather than a wild
// pointer when the index is past the end. The array's header and its first
// element sit at their own offsets inside the object, and those are what differ
// between the copies.
template <unsigned Header, unsigned Data>
void* NFS_THISCALL ByteAtChecked(void* self, unsigned index) {
    unsigned char* const owner = At<unsigned char*>(self, 8);
    if (index < ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
                    reinterpret_cast<const ::nfs::attrib::Array*>(
                        owner + Header))) {
        return owner + index + Data;
    }
    return ::nfs::attrib::DefaultValuePtr(1);
}

// One attribute of the owner read as a word, with the system's stand-in when
// the owner does not carry it. The owner is in ecx and the original never
// writes it: it arrives from this function's own caller and goes on untouched.
template <unsigned Key>
unsigned NFS_THISCALL AttribWordOrDefault(void* owner) {
    void* value = ::nfs::attrib::GetValuePtr(owner, Key, 0);
    if (value == nullptr) {
        value = ::nfs::attrib::DefaultValuePtr(4);
    }
    return *static_cast<const unsigned*>(value);
}

}  // namespace nfs::shape18

namespace {

NFS_BIND_CODE(0x00467fc0, nfs::shape18::ByteAtChecked<0x64u, 0x6cu>);
NFS_DIAGNOSTIC_CODE(0x00467fc0, nfs::shape18::ByteAtChecked<0x64u, 0x6cu>);
NFS_BIND_CODE(0x00564d30, nfs::shape18::ByteAtChecked<0x6eu, 0x76u>);
NFS_DIAGNOSTIC_CODE(0x00564d30, nfs::shape18::ByteAtChecked<0x6eu, 0x76u>);
NFS_BIND_CODE(0x005dcec0, nfs::shape18::AttribWordOrDefault<0x1d33241au>);
NFS_DIAGNOSTIC_CODE(0x005dcec0, nfs::shape18::AttribWordOrDefault<0x1d33241au>);
NFS_BIND_CODE(0x005dcf40, nfs::shape18::AttribWordOrDefault<0xa5f39dc7u>);
NFS_DIAGNOSTIC_CODE(0x005dcf40, nfs::shape18::AttribWordOrDefault<0xa5f39dc7u>);
NFS_BIND_CODE(0x00732a50, nfs::shape18::ByteAtChecked<0x10eu, 0x116u>);
NFS_DIAGNOSTIC_CODE(0x00732a50, nfs::shape18::ByteAtChecked<0x10eu, 0x116u>);
NFS_BIND_CODE(0x00732a80, nfs::shape18::ByteAtChecked<0x100u, 0x108u>);
NFS_DIAGNOSTIC_CODE(0x00732a80, nfs::shape18::ByteAtChecked<0x100u, 0x108u>);

}  // namespace
