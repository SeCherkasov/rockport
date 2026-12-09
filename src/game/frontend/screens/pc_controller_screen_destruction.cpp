#include "game/frontend/screens/arrayscrollermenu.h"
#include "game/frontend/screens/pc_controller_screen.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {

void* NFS_THISCALL PCControllerScreen::Destroy(PCControllerScreen* screen) {
    // Restore the derived identities before the accepted base/list teardown.
    // The base owns the embedded scroller; there is no second release here.
    auto* const fields = static_cast<volatile PCControllerScreen*>(screen);
    fields->base.table = NFS_AT(rdata_0089D204, 0x30);
    fields->scroller.table = NFS_AT(rdata_0089D204, 0x24);
    return reinterpret_cast<void*>(ArrayScrollerMenu::Destroy(screen));
}

PCControllerScreen* PCControllerScreen::DeleteFromFlags(
    PCControllerScreen* screen, const volatile unsigned char& flags) {
    Destroy(screen);
    // Read the original argument byte only after derived/base destruction.
    if ((flags & 1u) != 0) memory::runtime::Release(screen);
    return screen;
}

PCControllerScreen* NFS_THISCALL PCControllerScreen::Delete(PCControllerScreen*, unsigned) {
    // Only the actual original flags cell crosses this ABI seam. Callee saves
    // and the aligned helper frame belong to the compiler, not a native mirror.
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4"
        : : "i"(&PCControllerScreen::DeleteFromFlags) : "memory");
}

PCControllerScreen* NFS_THISCALL PCControllerScreen::DeleteFromScroller(ArrayScroller*, unsigned) {
    // The secondary table passes the embedded scroller; forward original S4.
    asm volatile("sub $0x2c,%%ecx\n\tjmp %P0"
                 : : "i"(&PCControllerScreen::Delete) : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0052a780, nfs::frontend::PCControllerScreen::Destroy);
NFS_DIAGNOSTIC_CODE(0x0052a780, nfs::frontend::PCControllerScreen::Destroy);
NFS_BIND_CODE(0x00545f50, nfs::frontend::PCControllerScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x00545f50, nfs::frontend::PCControllerScreen::Delete);
NFS_BIND_CODE(0x0052a7a0, nfs::frontend::PCControllerScreen::DeleteFromScroller);
NFS_DIAGNOSTIC_CODE(0x0052a7a0, nfs::frontend::PCControllerScreen::DeleteFromScroller);
