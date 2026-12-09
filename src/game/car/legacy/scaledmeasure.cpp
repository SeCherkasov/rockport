#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape12 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A measurement scaled twice: once by the number it was taken from and once by
// a constant the image holds. The original opens a slot with `push ecx`, writes
// the number into it and reads it back as a float after the call, which is its
// way of keeping the value across a call that returns in st(0); the order of
// the two multiplications is the original's and stays that way, floats not
// being associative.
template <unsigned Field, unsigned Object, unsigned Target>
float NFS_THISCALL ScaledMeasure(void* self) {
    float value = At<float>(At<void*>(self, Field), 0x5c);
    return CodeAt<float(void*, float)>(Target)(
               static_cast<unsigned char*>(self) + Object, value)
           * value * *reinterpret_cast<const float*>(NFS_AT_INT(sharedFloat0p00019040366));
}

}  // namespace nfs::shape12

namespace {

NFS_BIND_CODE(0x006a0370, nfs::shape12::ScaledMeasure<0xf8u, 0xf0u, 0x672fe0u>);
NFS_DIAGNOSTIC_CODE(0x006a0370, nfs::shape12::ScaledMeasure<0xf8u, 0xf0u, 0x672fe0u>);
NFS_BIND_CODE(0x006a1120, nfs::shape12::ScaledMeasure<0x8cu, 0x84u, 0x672fe0u>);
NFS_DIAGNOSTIC_CODE(0x006a1120, nfs::shape12::ScaledMeasure<0x8cu, 0x84u, 0x672fe0u>);
NFS_BIND_CODE(0x006a2b60, nfs::shape12::ScaledMeasure<0x88u, 0x80u, 0x672fe0u>);
NFS_DIAGNOSTIC_CODE(0x006a2b60, nfs::shape12::ScaledMeasure<0x88u, 0x80u, 0x672fe0u>);

}  // namespace
