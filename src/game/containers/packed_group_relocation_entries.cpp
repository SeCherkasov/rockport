#include "game/containers/packed_group_relocation.h"
#include "core/hook.h"

namespace nfs::containers {
extern "C" __attribute__((noipa, force_align_arg_pointer))
void* PackedGroupApplyIncoming(const volatile PackedGroupRelocationArguments* arguments) {
    return PackedGroupRelocation::ApplyIncoming(arguments);
}
extern "C" __attribute__((noipa, force_align_arg_pointer))
void* PackedGroupResolveIncoming(volatile PackedGroupResolveArguments* arguments) {
    return PackedGroupRelocation::ResolveIncoming(arguments);
}
#define PACKED_GROUP_FRONT(Name, Target) \
__attribute__((naked, noipa)) void* Name() { \
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t" \
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t" \
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" \
                 : : "i"(&Target) : "memory"); \
}
PACKED_GROUP_FRONT(ApplyPackedGroupFront, PackedGroupApplyIncoming)
PACKED_GROUP_FRONT(ResolvePackedGroupFront, PackedGroupResolveIncoming)
#undef PACKED_GROUP_FRONT
}  // namespace nfs::containers

NFS_BIND_CODE(0x005cf5f0, nfs::containers::PackedGroupRelocation::RelocateNode);
NFS_DIAGNOSTIC_CODE(0x005cf5f0, nfs::containers::PackedGroupRelocation::RelocateNode);
NFS_BIND_CODE(0x005d20f0, nfs::containers::ApplyPackedGroupFront);
NFS_DIAGNOSTIC_CODE(0x005d20f0, nfs::containers::ApplyPackedGroupFront);
NFS_BIND_CODE(0x005d3c50, nfs::containers::ResolvePackedGroupFront);
NFS_DIAGNOSTIC_CODE(0x005d3c50, nfs::containers::ResolvePackedGroupFront);
