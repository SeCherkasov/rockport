#include "game/frontend/screens/net_wait_screen.h"
#include "core/original.h"
#include "core/hook.h"
namespace nfs::frontend::net_wait_entries {
NetWaitScreen* NFS_THISCALL Initialize(void* screen, void* setup) {
    return static_cast<NetWaitScreen*>(screen)->Initialize(setup);
}
void NFS_THISCALL Destroy(void* screen) { static_cast<NetWaitScreen*>(screen)->Destroy(); }
void NFS_THISCALL Refresh(void* screen) { static_cast<NetWaitScreen*>(screen)->RefreshPage(); }
NetWaitScreen* DeleteBorrowed(NetWaitScreen* screen, const volatile unsigned* flags) {
    return screen->Delete(*flags);
}
__attribute__((naked, noipa)) NetWaitScreen* NFS_THISCALL Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4" :: "i"(&DeleteBorrowed) : "memory");
}
__attribute__((naked, noipa)) NetWaitScreen* Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&NetWaitScreen::Create) : "memory");
}
} // namespace nfs::frontend::net_wait_entries
#define NET_WAIT_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::net_wait_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::net_wait_entries::name)
NET_WAIT_ENTRY(0x0054e6d0, Initialize);
NET_WAIT_ENTRY(0x0054e750, Destroy);
NET_WAIT_ENTRY(0x0054e730, Delete);
NET_WAIT_ENTRY(0x00542260, Refresh);
NET_WAIT_ENTRY(0x00559030, Create);
#undef NET_WAIT_ENTRY
