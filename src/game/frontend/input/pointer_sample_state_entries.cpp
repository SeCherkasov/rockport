#include "game/frontend/input/pointer_sample_state.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
namespace {
void UpdateIncoming(PointerSampleState* state, PointerSamplePacket* packet) {
    state->UpdateBorrowed(*packet);
}
}  // namespace

// Native 0x005B01E0 holds the original sample pointer, but reads elapsed at
// 0x005B0221 only after publishing axes and the previous flag word.
__attribute__((naked, noipa))
void NFS_THISCALL PointerSampleState::Update(PointerSampleState*, const short*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 :: "i"(&UpdateIncoming) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b01e0, nfs::frontend::PointerSampleState::Update);
NFS_DIAGNOSTIC_CODE(0x005b01e0, nfs::frontend::PointerSampleState::Update);
