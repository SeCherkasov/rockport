#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape {

// neg/sbb: value ? Mask : 0, then + Add
template <unsigned Mask, unsigned Add>
unsigned NFS_STDCALL SelectConstAdd(unsigned value) {
    return (value != 0 ? Mask : 0u) + Add;
}

}  // namespace nfs::shape

namespace {

NFS_BIND_CODE(0x004b3740, nfs::shape::SelectConstAdd<0xfffffffbu, 0x4u>);
NFS_DIAGNOSTIC_CODE(0x004b3740, nfs::shape::SelectConstAdd<0xfffffffbu, 0x4u>);
NFS_BIND_CODE(0x004dea10, nfs::shape::SelectConstAdd<0xfffffff9u, 0x6u>);
NFS_DIAGNOSTIC_CODE(0x004dea10, nfs::shape::SelectConstAdd<0xfffffff9u, 0x6u>);
NFS_BIND_CODE(0x004e0a70, nfs::shape::SelectConstAdd<0xfffffffdu, 0x2u>);
NFS_DIAGNOSTIC_CODE(0x004e0a70, nfs::shape::SelectConstAdd<0xfffffffdu, 0x2u>);
NFS_BIND_CODE(0x004e0ed0, nfs::shape::SelectConstAdd<0xfffffff0u, 0xfu>);
NFS_DIAGNOSTIC_CODE(0x004e0ed0, nfs::shape::SelectConstAdd<0xfffffff0u, 0xfu>);

}  // namespace
