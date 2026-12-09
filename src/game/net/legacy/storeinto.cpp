#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// StoreInto, EA library unit 23.

namespace nfs::leaf {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// mov eax,[esp+8] / mov ecx,[esp+4] / mov [ecx+Off],eax / ret
template <unsigned Off>
void StoreInto(void* object, unsigned value) {
    At<unsigned>(object, Off) = value;
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x00836ed0, nfs::leaf::StoreInto<0xd0u>);
NFS_DIAGNOSTIC_CODE(0x00836ed0, nfs::leaf::StoreInto<0xd0u>);
NFS_BIND_CODE(0x00836ee0, nfs::leaf::StoreInto<0xa0u>);
NFS_DIAGNOSTIC_CODE(0x00836ee0, nfs::leaf::StoreInto<0xa0u>);
NFS_BIND_CODE(0x00836f90, nfs::leaf::StoreInto<0xc0u>);
NFS_DIAGNOSTIC_CODE(0x00836f90, nfs::leaf::StoreInto<0xc0u>);
NFS_BIND_CODE(0x008377a0, nfs::leaf::StoreInto<0x40u>);
NFS_DIAGNOSTIC_CODE(0x008377a0, nfs::leaf::StoreInto<0x40u>);
NFS_BIND_CODE(0x0083e550, nfs::leaf::StoreInto<0x34u>);
NFS_DIAGNOSTIC_CODE(0x0083e550, nfs::leaf::StoreInto<0x34u>);
NFS_BIND_CODE(0x00848590, nfs::leaf::StoreInto<0x4d4u>);
NFS_DIAGNOSTIC_CODE(0x00848590, nfs::leaf::StoreInto<0x4d4u>);
NFS_BIND_CODE(0x008485e0, nfs::leaf::StoreInto<0x4dcu>);
NFS_DIAGNOSTIC_CODE(0x008485e0, nfs::leaf::StoreInto<0x4dcu>);
NFS_BIND_CODE(0x00852c30, nfs::leaf::StoreInto<0x20u>);
NFS_DIAGNOSTIC_CODE(0x00852c30, nfs::leaf::StoreInto<0x20u>);
