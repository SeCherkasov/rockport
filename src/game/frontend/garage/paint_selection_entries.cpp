#include "game/frontend/garage/paint_selection_screen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::paint_selection_entries {
PaintSelectionScreen* NFS_THISCALL Initialize(void* screen,const void* setup) {
    return static_cast<PaintSelectionScreen*>(screen)->Initialize(setup);
}
void NFS_THISCALL Destroy(void* screen) { static_cast<PaintSelectionScreen*>(screen)->Destroy(); }
void NFS_THISCALL RefreshSelection(void* screen) { static_cast<PaintSelectionScreen*>(screen)->RefreshSelection(); }
void NFS_THISCALL RefreshHeader(void* screen) { static_cast<PaintSelectionScreen*>(screen)->RefreshHeader(); }
void NFS_THISCALL Notify(void* screen,unsigned message,void* first,void* second,void* third) {
    static_cast<PaintSelectionScreen*>(screen)->HandleMessage(message,first,second,third);
}
void BuildRowsBorrowed(PaintSelectionScreen* screen,const volatile unsigned* wanted) { screen->BuildPaintRows(*wanted); }
PaintSelectionScreen* DeleteBorrowed(PaintSelectionScreen* screen,const volatile unsigned* flags) { return screen->Delete(*flags); }
// Only the late native read of the true wanted/flags word needs a storage front.
__attribute__((naked,noipa)) void NFS_THISCALL BuildRows(void*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&BuildRowsBorrowed) : "memory");
}
__attribute__((naked,noipa)) PaintSelectionScreen* NFS_THISCALL Delete(void*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteBorrowed) : "memory");
}
__attribute__((naked,noipa)) PaintSelectionScreen* Create(const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&PaintSelectionScreen::Create) : "memory");
}
} // namespace nfs::frontend::paint_selection_entries
#define PAINT_ENTRY(address,name) \
    NFS_BIND_CODE(address,nfs::frontend::paint_selection_entries::name); \
    NFS_DIAGNOSTIC_CODE(address,nfs::frontend::paint_selection_entries::name)
PAINT_ENTRY(0x007bdfe0,Initialize);
PAINT_ENTRY(0x007bf210,Destroy);
PAINT_ENTRY(0x007bf1f0,Delete);
PAINT_ENTRY(0x005718c0,Create);
PAINT_ENTRY(0x007b8680,RefreshSelection);
PAINT_ENTRY(0x007b83a0,BuildRows);
PAINT_ENTRY(0x007b2a80,RefreshHeader);
PAINT_ENTRY(0x007be040,Notify);
#undef PAINT_ENTRY
