#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/career/pursuit_record_details.h"

#include "core/hook.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

void PursuitRecordDetailsScreen::HandleBorrowed(volatile unsigned* arguments) {
    if (arguments[0] != 0xe1fde1d1u) return;
    auto* const manager = *reinterpret_cast<ScreenPackageStack* const volatile*>(
        NFS_AT(publishedFrontendController));
    // Publish the replacement request into the actual incoming packet.
    // Native52E420..52E438 writes S16, S12, S8, then S4 after holding manager.
    arguments[3] = 0;
    arguments[2] = 0;
    arguments[1] = 0;
    arguments[0] = NFS_AT(rdata_0089D3B8);
    manager->OpenBorrowed(ScreenPackageStack::OpenKind::Switch, {arguments});
}

// Whole52E410..52E447: self unused, thiscall4/formal void, RET16.
// Borrow only the public argument cells; helper frames and residue are private.
void NFS_THISCALL PursuitRecordDetailsScreen::HandleMessage(
    PursuitRecordDetailsScreen*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $16"
                 :: "i"(&HandleBorrowed) : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0052e410, nfs::frontend::PursuitRecordDetailsScreen::HandleMessage);
NFS_DIAGNOSTIC_CODE(0x0052e410, nfs::frontend::PursuitRecordDetailsScreen::HandleMessage);
