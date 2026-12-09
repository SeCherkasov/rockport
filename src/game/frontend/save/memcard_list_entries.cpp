#include "game/frontend/save/memcard_list_screen.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend::memcard_list_entries {
MemcardListScreen* InitializeBorrowed(MemcardListScreen* screen,volatile unsigned* setup) { return screen->Initialize(*setup); }
MemcardListScreen* DeleteBorrowed(MemcardListScreen* screen,const volatile unsigned* flags) { return screen->Delete(*flags); }
void NotifyBorrowed(MemcardListScreen* screen,const volatile unsigned* arguments) { screen->HandleMessage(arguments); }
void* AddRecordBorrowed(MemcardListScreen* screen,const volatile unsigned* arguments) { return screen->AddRecord(arguments); }
// Only these native fronts expose the physical incoming cells. The service
// methods use C++ and do not constrain ordinary outgoing packet layout.
__attribute__((naked,noipa)) MemcardListScreen* NFS_THISCALL Initialize(void*,void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&InitializeBorrowed) : "memory");
}
__attribute__((naked,noipa)) MemcardListScreen* NFS_THISCALL Delete(void*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteBorrowed) : "memory");
}
__attribute__((naked,noipa)) void NFS_THISCALL Notify(void*,unsigned,unsigned,unsigned,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 :: "i"(&NotifyBorrowed) : "memory");
}
__attribute__((naked,noipa)) void* NFS_THISCALL AddRecord(void*,void*,void*,unsigned,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 :: "i"(&AddRecordBorrowed) : "memory");
}
__attribute__((naked,noipa)) MemcardListScreen* Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&MemcardListScreen::Create) : "memory");
}
void NFS_THISCALL Destroy(void* screen) { static_cast<MemcardListScreen*>(screen)->Destroy(); }
} // namespace nfs::frontend::memcard_list_entries
#define MEMCARD_ENTRY(address,name) \
    NFS_BIND_CODE(address,nfs::frontend::memcard_list_entries::name); \
    NFS_DIAGNOSTIC_CODE(address,nfs::frontend::memcard_list_entries::name)
MEMCARD_ENTRY(0x005445b0,Initialize);
MEMCARD_ENTRY(0x005449d0,Destroy);
MEMCARD_ENTRY(0x00544a30,Create);
MEMCARD_ENTRY(0x00544a90,AddRecord);
MEMCARD_ENTRY(0x00563820,Notify);
MEMCARD_ENTRY(0x0054fc40,Delete);
#undef MEMCARD_ENTRY
