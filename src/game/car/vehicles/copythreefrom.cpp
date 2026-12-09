#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// [ecx+Deep] -> fld [eax+Off] / fcomp ds:Global / one when greater
template <unsigned Deep, unsigned Off, auto Global>
unsigned NFS_THISCALL GreaterThanGlobal(void* self) {
    void* object = At<void*>(self, Deep);
    return At<float>(object, Off) > *reinterpret_cast<const float*>(Global.Address()) ? 1u
                                                                           : 0u;
}

// three words from [ecx+Base] out through the pointer argument
template <unsigned Base>
void* NFS_THISCALL CopyThreeFrom(void* self, void* out) {
    At<unsigned>(out, 0) = At<unsigned>(self, Base);
    At<unsigned>(out, 4) = At<unsigned>(self, Base + 4u);
    At<unsigned>(out, 8) = At<unsigned>(self, Base + 8u);
    return out;
}

}  // namespace nfs::shape

namespace {

NFS_BIND_CODE(0x00670e30, nfs::shape::CopyThreeFrom<0x98u>);
NFS_DIAGNOSTIC_CODE(0x00670e30, nfs::shape::CopyThreeFrom<0x98u>);
NFS_BIND_CODE(0x006a1190, nfs::shape::GreaterThanGlobal<0xdcu, 0x10u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x006a1190, nfs::shape::GreaterThanGlobal<0xdcu, 0x10u, NFS_COPY_LOCATION(sharedFloatZero)>);

}  // namespace
