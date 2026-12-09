#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::attrib {

struct Array;
unsigned NFS_THISCALL ArrayGetCount(const Array* array);
void* DefaultValuePtr(unsigned);

}  // namespace nfs::attrib

namespace nfs::shape16 {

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

// An indexed read that asks the array how long it is first, and hands back a
// stand-in rather than a wild pointer when the index is past the end. The
// elements are words and the first of them sits eight bytes in. All five copies
// carry the same numbers.
void* NFS_THISCALL ElementAtChecked(void* self, unsigned index) {
    unsigned char* const array = At<unsigned char*>(self, 8);
    if (index < ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
                    reinterpret_cast<const ::nfs::attrib::Array*>(array))) {
        return array + index * 4u + 8u;
    }
    return ::nfs::attrib::DefaultValuePtr(4u);
}

}  // namespace nfs::shape16

namespace {

NFS_BIND_CODE(0x00467f90, nfs::shape16::ElementAtChecked);
NFS_DIAGNOSTIC_CODE(0x00467f90, nfs::shape16::ElementAtChecked);
NFS_BIND_CODE(0x00668cd0, nfs::shape16::ElementAtChecked);
NFS_DIAGNOSTIC_CODE(0x00668cd0, nfs::shape16::ElementAtChecked);
NFS_BIND_CODE(0x00668d50, nfs::shape16::ElementAtChecked);
NFS_DIAGNOSTIC_CODE(0x00668d50, nfs::shape16::ElementAtChecked);
NFS_BIND_CODE(0x0068ae30, nfs::shape16::ElementAtChecked);
NFS_DIAGNOSTIC_CODE(0x0068ae30, nfs::shape16::ElementAtChecked);
NFS_BIND_CODE(0x006fe870, nfs::shape16::ElementAtChecked);
NFS_DIAGNOSTIC_CODE(0x006fe870, nfs::shape16::ElementAtChecked);

}  // namespace
