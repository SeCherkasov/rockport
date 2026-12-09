#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::leaf {

// mov al,[esp+4] / mov ds:G,al / ret
template <auto G>
void SetGlobalByte(unsigned value) {
    *reinterpret_cast<unsigned char*>(G.Address()) = static_cast<unsigned char>(value);
}

// mov eax,[esp+Slot] / ret 8 -- answers one of the two arguments
template <unsigned Slot>
unsigned NFS_STDCALL PickArg(unsigned first, unsigned second) {
    return Slot == 4u ? first : second;
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x00575b10, nfs::leaf::SetGlobalByte<NFS_COPY_LOCATION(bss_0091D3D0)>);
NFS_DIAGNOSTIC_CODE(0x00575b10, nfs::leaf::SetGlobalByte<NFS_COPY_LOCATION(bss_0091D3D0)>);
NFS_BIND_CODE(0x00575b30, nfs::leaf::SetGlobalByte<NFS_COPY_LOCATION(bss_0091D3D1)>);
NFS_DIAGNOSTIC_CODE(0x00575b30, nfs::leaf::SetGlobalByte<NFS_COPY_LOCATION(bss_0091D3D1)>);
NFS_BIND_CODE(0x00575b50, nfs::leaf::SetGlobalByte<NFS_COPY_LOCATION(bss_0091D3D2)>);
NFS_DIAGNOSTIC_CODE(0x00575b50, nfs::leaf::SetGlobalByte<NFS_COPY_LOCATION(bss_0091D3D2)>);
NFS_BIND_CODE(0x00622680, nfs::leaf::SetGlobalByte<NFS_COPY_LOCATION(bss_0091CF58)>);
NFS_DIAGNOSTIC_CODE(0x00622680, nfs::leaf::SetGlobalByte<NFS_COPY_LOCATION(bss_0091CF58)>);
NFS_BIND_CODE(0x005193e0, nfs::leaf::PickArg<8u>);
NFS_DIAGNOSTIC_CODE(0x005193e0, nfs::leaf::PickArg<8u>);
