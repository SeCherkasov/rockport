#include "game/anim/banks/bank_dispatch_tables.h"
#include "core/fill.h"
#include "core/original_data/shared/objects.h"
#include "game/frontend/original_data/objects.h"
#include "core/hook.h"
#include "core/original.h"

// Bodies of zAnim.obj that have no file of their own yet.

namespace nfs::leaf {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// mov eax,ecx / mov [eax],V0 / mov [eax+Off],V1 / ret
template <unsigned V0, unsigned Off, unsigned V1>
void* NFS_THISCALL InitTwo(void* self) {
    At<unsigned>(self, 0) = []() -> unsigned {
        if constexpr (V0 == 0x008936e8u) {
            return ::nfs::anim::AnimationBankDispatchTableAddress();
        } else if constexpr (V0 == 0x0089b1ecu) {
            return NFS_AT(rdata_0089B1DC, 0x10);
        } else {
            static_assert(V0 == 0x00000000u || V0 == 0x00000001u);
            return V0;
        }
    }();
    At<unsigned>(self, Off) = V1;
    return self;
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x00445260, nfs::leaf::InitTwo<0x00000000u, 0x8u, 0x00000000u>);
NFS_DIAGNOSTIC_CODE(0x00445260, nfs::leaf::InitTwo<0x00000000u, 0x8u, 0x00000000u>);
NFS_BIND_CODE(0x00448cb0, nfs::leaf::InitTwo<0x008936e8u, 0x4u, 0x00000000u>);
NFS_DIAGNOSTIC_CODE(0x00448cb0, nfs::leaf::InitTwo<0x008936e8u, 0x4u, 0x00000000u>);
NFS_BIND_CODE(0x004ab1b0, nfs::leaf::InitTwo<0x00000000u, 0x4u, 0x00000001u>);
NFS_DIAGNOSTIC_CODE(0x004ab1b0, nfs::leaf::InitTwo<0x00000000u, 0x4u, 0x00000001u>);
NFS_BIND_CODE(0x004fdb80, nfs::leaf::InitTwo<0x00000001u, 0x4u, 0x00000000u>);
NFS_DIAGNOSTIC_CODE(0x004fdb80, nfs::leaf::InitTwo<0x00000001u, 0x4u, 0x00000000u>);
NFS_BIND_CODE(0x00511aa0, nfs::leaf::InitTwo<0x0089b1ecu, 0x4u, 0xffffffffu>);
NFS_DIAGNOSTIC_CODE(0x00511aa0, nfs::leaf::InitTwo<0x0089b1ecu, 0x4u, 0xffffffffu>);
NFS_BIND_CODE(0x005cd1c0, nfs::leaf::InitTwo<0x00000001u, 0x4u, 0x00000000u>);
NFS_DIAGNOSTIC_CODE(0x005cd1c0, nfs::leaf::InitTwo<0x00000001u, 0x4u, 0x00000000u>);
NFS_BIND_CODE(0x005cd2b0, nfs::leaf::InitTwo<0x00000000u, 0x10u, 0x00000000u>);
NFS_DIAGNOSTIC_CODE(0x005cd2b0, nfs::leaf::InitTwo<0x00000000u, 0x10u, 0x00000000u>);
