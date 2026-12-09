#include "game/frontend/screens/scroll_text_screen.h"
#include "game/frontend/screens/scroll_text_screen2.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

bool ScrollTextScreen::ConsumeCreationRequest() {
    auto* const owner = *reinterpret_cast<unsigned char**>(NFS_AT(bss_0091CF90));
    if (owner[0x177] == 0) {
        return false;
    }
    owner[0x177] = 0;
    return true;
}

void* ScrollTextScreen::CreateSelected(void*) {
    // The helper gets an aligned call boundary. Restore the original stack
    // before either factory tail so both borrow the actual incoming S4.
    // This private alignment frame is not a native-frame identity claim.
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\t"
        "call %P0\n\t"
        "mov %%ebp,%%esp\n\t.cfi_def_cfa_register 4\n\t"
        "pop %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "testb %%al,%%al\n\tjnz 1f\n\t"
        "jmp %P1\n\t1: jmp %P2"
        : : "i"(&ScrollTextScreen::ConsumeCreationRequest),
            "i"(&ScrollTextScreen2::Create), "i"(&ScrollTextScreen::Create)
          : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00570a60, nfs::frontend::ScrollTextScreen::CreateSelected);
NFS_DIAGNOSTIC_CODE(0x00570a60, nfs::frontend::ScrollTextScreen::CreateSelected);
