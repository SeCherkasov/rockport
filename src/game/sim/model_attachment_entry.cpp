#include "game/sim/model_attachment_binding.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::sim {
struct ModelAttachmentEntry {
    static bool Attach(ModelAttachmentBinding* binding, void* const* object) {
        return binding->AttachArgument(*object);
    }
};
// The original reads the object argument after lazy list construction.
__attribute__((naked)) bool NFS_THISCALL Model_Attach_6fc150(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&ModelAttachmentEntry::Attach));
}
}  // namespace nfs::sim
NFS_BIND_CODE(0x006fc150, nfs::sim::Model_Attach_6fc150);
NFS_DIAGNOSTIC_CODE(0x006fc150, nfs::sim::Model_Attach_6fc150);
