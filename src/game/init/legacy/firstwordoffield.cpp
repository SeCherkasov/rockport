#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape9 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The first word of whatever the field holds, and nothing for an empty field.
template <unsigned Field>
unsigned NFS_THISCALL FirstWordOfField(void* self) {
    void* field = At<void*>(self, Field);
    return field == nullptr ? 0u : *static_cast<unsigned*>(field);
}

}  // namespace nfs::shape9

namespace {

NFS_BIND_CODE(0x006452d0, nfs::shape9::FirstWordOfField<0x1cu>);
NFS_DIAGNOSTIC_CODE(0x006452d0, nfs::shape9::FirstWordOfField<0x1cu>);

}  // namespace
