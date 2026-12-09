#pragma once

#include "core/original.h"

namespace nfs::audio {
namespace controller_entry {

template <class Controller>
Controller* DeleteWithFlags(Controller* self, const volatile unsigned* flags) {
    return static_cast<Controller*>(self->Delete(*flags));
}

}  // namespace controller_entry

// Scalar deleting slots pass the original flag word by reference so the
// owning destructor runs before its low byte is read.
template <class Controller>
__attribute__((naked, noipa))
Controller* NFS_THISCALL DeleteSoundControllerEntry(Controller*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&controller_entry::DeleteWithFlags<Controller>));
}

}  // namespace nfs::audio
