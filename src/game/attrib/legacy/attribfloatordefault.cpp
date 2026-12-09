#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {

struct Array;
unsigned NFS_THISCALL ArrayGetCount(const Array* array);
void* DefaultValuePtr(unsigned);

}  // namespace nfs::attrib

namespace nfs::shape19 {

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

// The array hangs off a field, its count sits a fixed distance into it, and the
// floats follow the count. An index past the end is answered with the shared
// default rather than with a read: the original asks for a four-byte default and
// loads the float from whatever address comes back.
template <unsigned Field, unsigned Count, unsigned Data>
float NFS_THISCALL AttribFloatOrDefault(void* self, unsigned index) {
    unsigned char* const array = At<unsigned char*>(self, Field);
    const unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        reinterpret_cast<const ::nfs::attrib::Array*>(array + Count));
    if (index < count) {
        return *reinterpret_cast<const float*>(array + index * 4u + Data);
    }
    return *static_cast<const float*>(::nfs::attrib::DefaultValuePtr(4u));
}

}  // namespace nfs::shape19

namespace {

NFS_BIND_CODE(0x006a0f20, nfs::shape19::AttribFloatOrDefault<0xf4u, 0x40u, 0x48u>);
NFS_DIAGNOSTIC_CODE(0x006a0f20, nfs::shape19::AttribFloatOrDefault<0xf4u, 0x40u, 0x48u>);

}  // namespace
