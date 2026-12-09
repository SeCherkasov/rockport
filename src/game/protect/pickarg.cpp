#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::leaf {

// mov eax,[esp+Slot] / ret 8 -- answers one of the two arguments
template <unsigned Slot>
unsigned NFS_STDCALL PickArg(unsigned first, unsigned second) {
    return Slot == 4u ? first : second;
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x00578c50, nfs::leaf::PickArg<4u>);
NFS_DIAGNOSTIC_CODE(0x00578c50, nfs::leaf::PickArg<4u>);
NFS_BIND_CODE(0x00656420, nfs::leaf::PickArg<8u>);
NFS_DIAGNOSTIC_CODE(0x00656420, nfs::leaf::PickArg<8u>);
NFS_BIND_CODE(0x00656730, nfs::leaf::PickArg<8u>);
NFS_DIAGNOSTIC_CODE(0x00656730, nfs::leaf::PickArg<8u>);
NFS_BIND_CODE(0x00656d90, nfs::leaf::PickArg<4u>);
NFS_DIAGNOSTIC_CODE(0x00656d90, nfs::leaf::PickArg<4u>);
NFS_BIND_CODE(0x006573b0, nfs::leaf::PickArg<4u>);
NFS_DIAGNOSTIC_CODE(0x006573b0, nfs::leaf::PickArg<4u>);
NFS_BIND_CODE(0x006cd4f0, nfs::leaf::PickArg<8u>);
NFS_DIAGNOSTIC_CODE(0x006cd4f0, nfs::leaf::PickArg<8u>);
NFS_BIND_CODE(0x006cdb10, nfs::leaf::PickArg<8u>);
NFS_DIAGNOSTIC_CODE(0x006cdb10, nfs::leaf::PickArg<8u>);
NFS_BIND_CODE(0x006ce4d0, nfs::leaf::PickArg<4u>);
NFS_DIAGNOSTIC_CODE(0x006ce4d0, nfs::leaf::PickArg<4u>);
NFS_BIND_CODE(0x007a8900, nfs::leaf::PickArg<8u>);
NFS_DIAGNOSTIC_CODE(0x007a8900, nfs::leaf::PickArg<8u>);
