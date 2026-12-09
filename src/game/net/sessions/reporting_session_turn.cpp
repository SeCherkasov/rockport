#include "game/net/sessions/reporting_sessions.h"
#include "game/net/sessions/reporting_session.h"
#include "core/hook.h"

namespace nfs::net {

int ReportingSessions::RunTurn(void* session, unsigned incomingReply,
                               unsigned automaticOnly) {
    using Word = unsigned __attribute__((may_alias));
    // The auto property at +180 is a full DWORD; only exactly 1 enables turns.
    if (automaticOnly != 0 && *reinterpret_cast<const volatile Word*>(
            reinterpret_cast<unsigned>(session) + 0x180u) != 1u) {
        return static_cast<int>(incomingReply);
    }
    // Hold the initial receiver across all three operations, as native EBX does.
    ReportingSession::Publish(0u, static_cast<ReportingSession*>(session));
    ReportingSessions::AdvanceLinks(session);
    return ReportingSessions::SweepMarkedPeers(session);
}

int ReportingSessions::Turn(void*) {
    asm volatile(
        "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[turn]\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        :: [turn] "i"(&RunTurn) : "memory");
}

int ReportingSessions::TurnWhenLive(void*) {
    asm volatile(
        "push $1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[turn]\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        :: [turn] "i"(&RunTurn) : "memory");
}
} // namespace nfs::net

NFS_BIND_CODE(0x0085d0f0, nfs::net::ReportingSessions::Turn);
NFS_DIAGNOSTIC_CODE(0x0085d0f0, nfs::net::ReportingSessions::Turn);
NFS_BIND_CODE(0x0085d110, nfs::net::ReportingSessions::TurnWhenLive);
NFS_DIAGNOSTIC_CODE(0x0085d110, nfs::net::ReportingSessions::TurnWhenLive);
