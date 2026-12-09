#include "game/sim/player/local_player.h"

#include "core/hook.h"

namespace nfs::sim {
struct LocalPlayerLifecycleEntries {
    static void* Delete(LocalPlayer* player, const volatile unsigned* flags) {
        return player->DeleteArgument(*flags);
    }
};
namespace {
struct FactoryArgs { unsigned word[4]; };
}
void* NFS_THISCALL Construct_6fca30(void* self, FactoryArgs) {
    return LocalPlayer::Initialize(self);
}
void NFS_THISCALL Destroy_6f8db0(void* self) {
    static_cast<LocalPlayer*>(self)->Destroy();
}
__attribute__((naked)) void* NFS_THISCALL LocalPlayer_Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&LocalPlayerLifecycleEntries::Delete));
}

template <unsigned Offset>
void* NFS_THISCALL DeleteLocalPlayerFromInterface(void* face, unsigned flags) {
    return LocalPlayer::FromInterface(face, Offset).Delete(flags);
}
}  // namespace nfs::sim
NFS_BIND_CODE(0x006fca30, nfs::sim::Construct_6fca30);
NFS_DIAGNOSTIC_CODE(0x006fca30, nfs::sim::Construct_6fca30);
NFS_BIND_CODE(0x006f8db0, nfs::sim::Destroy_6f8db0);
NFS_DIAGNOSTIC_CODE(0x006f8db0, nfs::sim::Destroy_6f8db0);
NFS_BIND_CODE(0x006fac10, nfs::sim::LocalPlayer_Delete);
NFS_DIAGNOSTIC_CODE(0x006fac10, nfs::sim::LocalPlayer_Delete);

NFS_BIND_CODE(0x006f8fc0, nfs::sim::DeleteLocalPlayerFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x006f8fc0, nfs::sim::DeleteLocalPlayerFromInterface<0x08u>);
NFS_BIND_CODE(0x006f8fd0, nfs::sim::DeleteLocalPlayerFromInterface<0x2cu>);
NFS_DIAGNOSTIC_CODE(0x006f8fd0, nfs::sim::DeleteLocalPlayerFromInterface<0x2cu>);
NFS_BIND_CODE(0x006f8fe0, nfs::sim::DeleteLocalPlayerFromInterface<0x38u>);
NFS_DIAGNOSTIC_CODE(0x006f8fe0, nfs::sim::DeleteLocalPlayerFromInterface<0x38u>);
NFS_BIND_CODE(0x006f8ff0, nfs::sim::DeleteLocalPlayerFromInterface<0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006f8ff0, nfs::sim::DeleteLocalPlayerFromInterface<0x4cu>);
