#include "game/frontend/screens/screen_layer_records.h"
#include "core/hook.h"
namespace nfs::frontend::screen_layer_entries {
unsigned __attribute__((noipa, force_align_arg_pointer)) Release(void* record) {
    return ScreenLayerRecords::Release(static_cast<ScreenLayerRecord*>(record));
}
unsigned __attribute__((noipa, force_align_arg_pointer)) DrainBody(
        ScreenLayerRecord* head, unsigned incomingReply) {
    return ScreenLayerRecords::Drain(head, incomingReply);
}
unsigned NFS_THISCALL Drain(void*) {
    // Empty native rings leave the incoming EAX intact; carry it through C++.
    asm volatile("pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                 : : "i"(&DrainBody));
}
void* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) Delete(void* record, unsigned flags) {
    if ((flags & 1u) != 0) ScreenLayerRecords::Release(static_cast<ScreenLayerRecord*>(record));
    return record;
}
}
NFS_BIND_CODE(0x0056fa10, nfs::frontend::screen_layer_entries::Release);
NFS_DIAGNOSTIC_CODE(0x0056fa10, nfs::frontend::screen_layer_entries::Release);
NFS_BIND_CODE(0x0058aff0, nfs::frontend::screen_layer_entries::Drain);
NFS_DIAGNOSTIC_CODE(0x0058aff0, nfs::frontend::screen_layer_entries::Drain);

namespace nfs::frontend::screen_layer_entries {

// Drain returns the incoming EAX when the record ring is empty.
__attribute__((naked, noipa)) unsigned NFS_THISCALL DrainFromScreen(void*) {
    asm volatile("addl $0x18, %%ecx\n\tjmp %P0"
                 : : "i"(&Drain) : "memory");
}

}  // namespace nfs::frontend::screen_layer_entries

NFS_BIND_CODE(0x00591450, nfs::frontend::screen_layer_entries::DrainFromScreen);
NFS_DIAGNOSTIC_CODE(0x00591450, nfs::frontend::screen_layer_entries::DrainFromScreen);
