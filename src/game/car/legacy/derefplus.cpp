#include "core/hook.h"
#include "core/original.h"

namespace nfs::leaf {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// mov eax,[ecx+Off] / mov eax,[eax] / add eax,Add / ret
template <unsigned Off, unsigned Add>
unsigned NFS_THISCALL DerefPlus(void* self) {
    return *At<unsigned*>(self, Off) + Add;
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x00671010, nfs::leaf::DerefPlus<0x28u, 0x40u>);
NFS_DIAGNOSTIC_CODE(0x00671010, nfs::leaf::DerefPlus<0x28u, 0x40u>);
NFS_BIND_CODE(0x00671060, nfs::leaf::DerefPlus<0x28u, 0x50u>);
NFS_DIAGNOSTIC_CODE(0x00671060, nfs::leaf::DerefPlus<0x28u, 0x50u>);
NFS_BIND_CODE(0x00671070, nfs::leaf::DerefPlus<0x28u, 0x60u>);
NFS_DIAGNOSTIC_CODE(0x00671070, nfs::leaf::DerefPlus<0x28u, 0x60u>);
NFS_BIND_CODE(0x006710a0, nfs::leaf::DerefPlus<0x28u, 0x70u>);
NFS_DIAGNOSTIC_CODE(0x006710a0, nfs::leaf::DerefPlus<0x28u, 0x70u>);
NFS_BIND_CODE(0x006710b0, nfs::leaf::DerefPlus<0x28u, 0x80u>);
NFS_DIAGNOSTIC_CODE(0x006710b0, nfs::leaf::DerefPlus<0x28u, 0x80u>);
NFS_BIND_CODE(0x006710c0, nfs::leaf::DerefPlus<0x28u, 0x90u>);
NFS_DIAGNOSTIC_CODE(0x006710c0, nfs::leaf::DerefPlus<0x28u, 0x90u>);
NFS_BIND_CODE(0x006710d0, nfs::leaf::DerefPlus<0x28u, 0x70u>);
NFS_DIAGNOSTIC_CODE(0x006710d0, nfs::leaf::DerefPlus<0x28u, 0x70u>);
NFS_BIND_CODE(0x006710e0, nfs::leaf::DerefPlus<0x18u, 0x70u>);
NFS_DIAGNOSTIC_CODE(0x006710e0, nfs::leaf::DerefPlus<0x18u, 0x70u>);
NFS_BIND_CODE(0x00671130, nfs::leaf::DerefPlus<0x18u, 0x40u>);
NFS_DIAGNOSTIC_CODE(0x00671130, nfs::leaf::DerefPlus<0x18u, 0x40u>);
NFS_BIND_CODE(0x006b6360, nfs::leaf::DerefPlus<0x18u, 0x10u>);
NFS_DIAGNOSTIC_CODE(0x006b6360, nfs::leaf::DerefPlus<0x18u, 0x10u>);
NFS_BIND_CODE(0x006b6370, nfs::leaf::DerefPlus<0x18u, 0x20u>);
NFS_DIAGNOSTIC_CODE(0x006b6370, nfs::leaf::DerefPlus<0x18u, 0x20u>);
NFS_BIND_CODE(0x006b6380, nfs::leaf::DerefPlus<0x18u, 0x30u>);
NFS_DIAGNOSTIC_CODE(0x006b6380, nfs::leaf::DerefPlus<0x18u, 0x30u>);
