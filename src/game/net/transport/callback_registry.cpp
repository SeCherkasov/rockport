#include "game/net/transport/callback_registry.h"
#include "game/net/transport/socket_subsystem.h"
#include "game/time/clock.h"
#include "core/hook.h"

namespace nfs::net {
namespace {
constinit CallbackRegistry callbackTable{};
constinit volatile unsigned pollDeadline{};

// Return completely before entering a callback with its native two-cell packet.
__attribute__((noipa, force_align_arg_pointer)) unsigned ReadCallbackTick() {
    return ::nfs::time::TickCount();
}

volatile unsigned& PollDeadline() {
    return pollDeadline;
}

// 83FF00: EDX tells the entry to run the table; EAX is the word the
// original returns if it skips the walk or the callback table is empty.
__attribute__((noipa, force_align_arg_pointer)) unsigned long long PreparePoll() {
    constexpr unsigned long long run = 1ull << 32;
    if (SocketSubsystem::Query(SocketQuery::Open) == 0) return run;
    const unsigned now = ::nfs::time::TickCount();
    if (now < PollDeadline()) return now;
    const unsigned next = ::nfs::time::TickCount() + 5u;
    PollDeadline() = next;
    return run | next;
}
}  // namespace
CallbackRegistry& CallbackRegistry::Shared() {
    return callbackTable;
}
// 83FE30: duplicate comparison precedes the first-hole test, even for zero.
int CallbackRegistry::Add(Function* function, void* context) {
    for (auto& entry : Shared().entries) {
        Function* const held = entry.function;
        if (held == function && entry.context == context) return -1;
        if (held == nullptr) {
            entry.context = context;
            entry.function = function;
            return 0;
        }
    }
    return -2;
}
// 83FE80: holes do not terminate the search; unpublish before clearing context.
int CallbackRegistry::Remove(Function* function, void* context) {
    for (auto& entry : Shared().entries) {
        if (entry.function == function && entry.context == context) {
            entry.function = nullptr;
            entry.context = nullptr;
            return 0;
        }
    }
    return -1;
}
// 83FF40: a free entry's context remains untouched; EAX ends one past the table.
unsigned CallbackRegistry::Clear() {
    auto& registry = Shared();
    for (auto& entry : registry.entries) {
        if (entry.function != nullptr) {
            entry.function = nullptr;
            entry.context = nullptr;
        }
    }
    PollDeadline() = 0;
    return reinterpret_cast<unsigned>(registry.entries + 16);
}
// 83FED0: physical ESI and EAX are part of the callback and raw-entry contract.
// Test the function before Tick, then reload context and function after it.
unsigned CallbackRegistry::Run() {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov $%c[table],%%esi\n\t"
        "1: cmpl $0,(%%esi)\n\tje 2f\n\t"
        "call %P[tick]\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov 4(%%esi),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call *(%%esi)\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "2: add $8,%%esi\n\t"
        "cmp $%c[limit],%%esi\n\tjl 1b\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        :: [tick] "i" (&ReadCallbackTick),
           [table] "i" (&callbackTable),
           [limit] "i" (callbackTable.entries + 16)
        : "memory", "cc");
}

unsigned CallbackRegistry::Poll() {
    asm volatile(
        "call %P[prepare]\n\ttest %%edx,%%edx\n\tjz 1f\n\t"
        "jmp %P[run]\n\t1: ret"
        :: [prepare] "i"(&PreparePoll), [run] "i"(&Run)
        : "eax", "edx", "ecx", "cc", "memory");
}
}  // namespace nfs::net
NFS_BIND_CODE(0x0083fe30, nfs::net::CallbackRegistry::Add);
NFS_DIAGNOSTIC_CODE(0x0083fe30, nfs::net::CallbackRegistry::Add);
NFS_BIND_CODE(0x0083fe80, nfs::net::CallbackRegistry::Remove);
NFS_DIAGNOSTIC_CODE(0x0083fe80, nfs::net::CallbackRegistry::Remove);
NFS_BIND_CODE(0x0083fed0, nfs::net::CallbackRegistry::Run);
NFS_DIAGNOSTIC_CODE(0x0083fed0, nfs::net::CallbackRegistry::Run);
NFS_BIND_CODE(0x0083ff00, nfs::net::CallbackRegistry::Poll);
NFS_DIAGNOSTIC_CODE(0x0083ff00, nfs::net::CallbackRegistry::Poll);
NFS_BIND_CODE(0x0083ff40, nfs::net::CallbackRegistry::Clear);
NFS_DIAGNOSTIC_CODE(0x0083ff40, nfs::net::CallbackRegistry::Clear);
