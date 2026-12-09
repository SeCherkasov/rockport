#include "game/lua/bindings/post_race_script_flow.h"
#include "core/hook.h"

namespace nfs::lua {
// Ranking's mode/test/finalization callbacks precede reads of the original
// racer and fallback formals. Keep the caller's actual words borrowed.
__attribute__((naked, noipa)) int PostRaceScriptFlow::Ranking(void*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&RankingIncoming) : "memory");
}
} // namespace nfs::lua
NFS_BIND_CODE(0x006058b0, nfs::lua::PostRaceScriptFlow::Ranking);
NFS_DIAGNOSTIC_CODE(0x006058b0, nfs::lua::PostRaceScriptFlow::Ranking);
NFS_BIND_CODE(0x0060deb0, nfs::lua::PostRaceScriptFlow::Abandon);
NFS_DIAGNOSTIC_CODE(0x0060deb0, nfs::lua::PostRaceScriptFlow::Abandon);
NFS_BIND_CODE(0x00611f20, nfs::lua::PostRaceScriptFlow::Enter);
NFS_DIAGNOSTIC_CODE(0x00611f20, nfs::lua::PostRaceScriptFlow::Enter);
NFS_BIND_CODE(0x006120c0, nfs::lua::PostRaceScriptFlow::ShowSummary);
NFS_DIAGNOSTIC_CODE(0x006120c0, nfs::lua::PostRaceScriptFlow::ShowSummary);
