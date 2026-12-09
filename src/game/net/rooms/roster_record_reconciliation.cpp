#include "game/net/sessions/request_completion_session.h"

#include <bit>
#include "core/hook.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/net/rooms/lobby_roster.h"
#include "game/net/rooms/lobby_session.h"
namespace nfs::sweep17 { void* AttachRecord_836b60(void*, void*); }
namespace nfs::net {
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
unsigned Read(const void* base, unsigned offset = 0) {
    return *reinterpret_cast<const volatile Word*>(reinterpret_cast<unsigned>(base) + offset);
}
void Store(void* base, unsigned offset, unsigned value) {
    *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(base) + offset) = value;
}
bool HasRecordChange(const volatile unsigned* first, volatile unsigned* second) {
    // The two values are read only after the initial record lookup callback.
    const unsigned before = first[0xf8 / 4];
    const unsigned after = second[0xf8 / 4];
    if (before == after) return false;
    if ((before & 0x100000) != 0 && (after & 0x204) != 0)
        second[0xf8 / 4] = after & ~0x100000u;
    return true;
}
void* ReconcileIncoming(volatile unsigned*) __attribute__((noipa, force_align_arg_pointer));
void* ReconcileIncoming(volatile unsigned* arguments) {
    auto* const self = reinterpret_cast<RequestCompletionSession*>(arguments[0]);
    const volatile unsigned* const first = arguments + 1;
    volatile unsigned* const second = arguments + 0x48;
    const char* const name = reinterpret_cast<const char*>(const_cast<unsigned*>(second));
    void* const initialService = reinterpret_cast<void*>(Read(self, 8));
    void* entry = NetworkNameLookup::FindRecord(initialService, name);
    if (entry == nullptr || HasRecordChange(first, second)) {
        const int timeout = std::bit_cast<int>(Read(self, 0xb0));
        auto* const service = reinterpret_cast<LobbySession*>(Read(self, 8));
        // Dependency: accepted room-service owner API, patch de06f878....
        const int filed = LobbySession::PublishRosterAddition(service,
            const_cast<unsigned*>(second), reinterpret_cast<void*>(&RequestCompletionSession::Complete), self, timeout);
        if (filed != 0) {
            Store(self, 0x10, static_cast<unsigned>(filed));
            return nullptr;
        }
        Store(self, 0x10, ~0u);
        if (entry != nullptr) return nullptr;
        void* const currentService = reinterpret_cast<void*>(Read(self, 8));
        entry = NetworkNameLookup::FindRecord(currentService, name);
    }
    return sweep17::AttachRecord_836b60(self, entry);
}
} // namespace

void* RequestCompletionSession::ReconcileRosterRecords(
    RequestCompletionSession*, LobbyRosterRecord, LobbyRosterRecord) {
    // One explicit owner and two in-place 0x47-DWORD values. Borrow caller
    // homes rather than copying the records again after an external lookup.
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tlea 8(%%ebp),%%eax\n\t"
        "and $-16,%%esp\n\tsub $12,%%esp\n\tpush %%eax\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [body] "i"(&ReconcileIncoming) : "memory", "cc");
}
} // namespace nfs::net
NFS_BIND_CODE(0x00836c90, nfs::net::RequestCompletionSession::ReconcileRosterRecords);
NFS_DIAGNOSTIC_CODE(0x00836c90, nfs::net::RequestCompletionSession::ReconcileRosterRecords);
