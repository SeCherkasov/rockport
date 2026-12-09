#include "game/frontend/online/lan_server_selection_screen.h"
#include "core/original.h"
#include "core/hook.h"
namespace nfs::frontend::lan_server_entries {
LanServerSelectionScreen* NFS_THISCALL Initialize(void* screen,void* setup) {
    return static_cast<LanServerSelectionScreen*>(screen)->Initialize(setup);
}
void NFS_THISCALL Destroy(void* screen) { static_cast<LanServerSelectionScreen*>(screen)->Destroy(); }
void NFS_THISCALL RebuildRows(void* screen) { static_cast<LanServerSelectionScreen*>(screen)->RebuildRows(); }
__attribute__((noipa,force_align_arg_pointer))
unsigned NFS_THISCALL RefreshDiscovery(void* screen) {
    return static_cast<LanServerSelectionScreen*>(screen)->RefreshDiscovery();
}
LanServerSelectionScreen* DeleteBorrowed(LanServerSelectionScreen* screen,const volatile unsigned* flags) {
    return screen->Delete(*flags);
}
void NotifyBorrowed(LanServerSelectionScreen* screen,volatile unsigned* arguments) {
    screen->HandleMessage(arguments);
}
__attribute__((naked,noipa)) LanServerSelectionScreen* NFS_THISCALL Delete(void*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4" :: "i"(&DeleteBorrowed) : "memory");
}
__attribute__((naked,noipa)) LanServerSelectionScreen* Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&LanServerSelectionScreen::Create) : "memory");
}
__attribute__((naked,noipa)) void NFS_THISCALL Notify(void*,unsigned,unsigned,unsigned,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $16" :: "i"(&NotifyBorrowed) : "memory");
}
} // namespace nfs::frontend::lan_server_entries
#define LAN_SERVER_ENTRY(address,name) \
    NFS_BIND_CODE(address,nfs::frontend::lan_server_entries::name); \
    NFS_DIAGNOSTIC_CODE(address,nfs::frontend::lan_server_entries::name)
LAN_SERVER_ENTRY(0x00560470,Initialize);
LAN_SERVER_ENTRY(0x00542170,Destroy);
LAN_SERVER_ENTRY(0x0054e470,Delete);
LAN_SERVER_ENTRY(0x00562a30,Create);
LAN_SERVER_ENTRY(0x0054e560,RebuildRows);
LAN_SERVER_ENTRY(0x00558df0,RefreshDiscovery);
LAN_SERVER_ENTRY(0x00560640,Notify);
#undef LAN_SERVER_ENTRY
