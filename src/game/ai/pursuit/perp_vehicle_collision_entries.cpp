#include "game/ai/pursuit/perp_vehicle_collision.h"
#include "core/hook.h"

namespace nfs::ai {
unsigned PerpCollisionArgumentsEntry(void* part, volatile PerpCollisionArguments* arguments) {
    auto* const owner = reinterpret_cast<AIPerpVehicle*>(static_cast<unsigned char*>(part) - 0x760);
    return owner->OnCausedCollision(*arguments);
}
// Native4299B0 receives the +760 interface part and three borrowed words.
// EAX is the filtered owner or the complete notice callback's response.
__attribute__((naked)) unsigned NFS_THISCALL OnCausedCollision_4299b0(
    void*, void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $12\n\t" : : "i"(&PerpCollisionArgumentsEntry));
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x004299b0, nfs::ai::OnCausedCollision_4299b0);
NFS_DIAGNOSTIC_CODE(0x004299b0, nfs::ai::OnCausedCollision_4299b0);
