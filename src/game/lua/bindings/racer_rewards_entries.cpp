#include "game/lua/bindings/racer_rewards.h"
#include "core/hook.h"

namespace nfs::math {
template<unsigned Field> void NFS_THISCALL AccumulateAboveZero(void*, float);
}

namespace nfs::lua {
// Keep a signaling-NaN payload raw until the accepted accumulator sees it.
__attribute__((naked, noipa)) void RacerRewards::AccumulatePoints(void*, unsigned) {
    asm volatile("movl 4(%%esp),%%ecx\n\tpushl 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&math::AccumulateAboveZero<0x120u>) : "memory");
}

// Providers can mutate the caller's original reward formal before it is
// consumed. Borrow that physical packet instead of copying its words.
__attribute__((naked, noipa)) void RacerRewards::AwardPoints(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&AwardPointsIncoming) : "memory");
}
__attribute__((naked, noipa)) void RacerRewards::AwardPlayerBounty(unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&AwardBountyIncoming) : "memory");
}
} // namespace nfs::lua
NFS_BIND_CODE(0x0060e030, nfs::lua::RacerRewards::AwardPoints);
NFS_DIAGNOSTIC_CODE(0x0060e030, nfs::lua::RacerRewards::AwardPoints);
NFS_BIND_CODE(0x00612130, nfs::lua::RacerRewards::AwardPoints);
NFS_DIAGNOSTIC_CODE(0x00612130, nfs::lua::RacerRewards::AwardPoints);
NFS_BIND_CODE(0x00612220, nfs::lua::RacerRewards::AwardPlayerBounty);
NFS_DIAGNOSTIC_CODE(0x00612220, nfs::lua::RacerRewards::AwardPlayerBounty);
NFS_BIND_CODE(0x00612300, nfs::lua::RacerRewards::PlayerBounty);
NFS_DIAGNOSTIC_CODE(0x00612300, nfs::lua::RacerRewards::PlayerBounty);
