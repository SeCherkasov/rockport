#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::leaf {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// mov eax,[ecx+Off] / test / je / mov eax,[eax+Inner] / ret
template <unsigned Off, unsigned Inner>
unsigned NFS_THISCALL FieldOfField(void* self) {
    void* const target = At<void*>(self, Off);
    return target == nullptr ? 0u : At<unsigned>(target, Inner);
}

}  // namespace nfs::leaf

namespace nfs::car {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::car

namespace nfs::leaf18 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::leaf18

NFS_BIND_CODE(0x006870d0, nfs::leaf::FieldOfField<0x50u, 0x8u>);
NFS_DIAGNOSTIC_CODE(0x006870d0, nfs::leaf::FieldOfField<0x50u, 0x8u>);
