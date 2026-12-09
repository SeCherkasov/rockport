#include "game/net/sessions/runtime_storage.h"
#include "game/net/sessions/sessionrecords.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/link/reporting_runtime.h"
#include "game/net/sessions/pending_request.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/thread/system_mutex.h"
#include "game/memory/runtime_memory.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { int Compare(const char*, const char*); }
namespace nfs::sweep04 { void* GetSingleton_79a9e0(); }
namespace nfs::net {
// Existing provider declarations; these operations remain separate owners.
void ReadSessionLine_845290(void*, const char*);
void NFS_THISCALL SendToEntry_79a5c0(void*, char*, int, int, int);
void NFS_THISCALL PostCopy_78c500(void*, void*);
int NFS_THISCALL QueueMessageNode_795610(void*);

namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
unsigned Read(const void* base, unsigned offset = 0) {
    return *reinterpret_cast<const volatile Word*>(reinterpret_cast<unsigned>(base) + offset);
}
void Write(void* base, unsigned offset, unsigned value) {
    *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(base) + offset) = value;
}
void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
void* Member(const void* base, unsigned offset) {
    return Pointer(reinterpret_cast<unsigned>(base) + offset);
}
}

void* RosterOwnerPrefix::SynchronizeJoinedRoom(
        RosterRecordPrefix* session, const volatile unsigned* arguments, void* result) {
    void* const profile = Pointer(Read(Pointer(NFS_AT(bss_0091CF90))));
    const char* const persona = frontend::SelectedIdentityStorage(
        static_cast<unsigned char*>(profile) + 0x134);
    if (str::Compare(static_cast<const char*>(Member(session, 0x38)), persona) == 0) {
        Write(Pointer(NFS_AT(networkServerMode)), 0, 1);
        const unsigned id = Read(session);
        auto* const runtime = ReportingRuntime::Global();
        ReportingRuntime::SubmitLocalPeer(runtime, id, 3);
        return result;
    }

    Write(Pointer(NFS_AT(networkServerMode)), 0, 0);
    const unsigned id = Read(session);
    auto* const room = static_cast<char*>(Member(session, 0x214));
    const unsigned text = reinterpret_cast<unsigned>(Member(session, 0x4c));
    auto* const runtime = ReportingRuntime::Global();
    // The established provider accepts four physical words. Its trailing two
    // are unused; keep their native pointer bits and mode without new policy.
    SendToEntry_79a5c0(runtime, room, Signed(id), Signed(text), 3);

    bool synchronized = false;
    int index = 1;
    int count = Signed(Read(session, 0x20c));
    unsigned member = reinterpret_cast<unsigned>(Member(session, 0x2a0));
    while (index < count) {
        synchronized = true;
        auto* const heldRuntime = ReportingRuntime::Global();
        thread::SystemMutex::Lock(Pointer(NFS_AT(bss_009B42B8)));
        platform::InterlockedIncrement(reinterpret_cast<long*>(NFS_AT(bss_009B42D4)));
        PostCopy_78c500(heldRuntime, Pointer(member));
        platform::InterlockedDecrement(reinterpret_cast<long*>(NFS_AT(bss_009B42D4)));
        thread::SystemMutex::Unlock(Pointer(NFS_AT(bss_009B42B8)));
        count = Signed(Read(session, 0x20c));
        ++index;
        member += 0x8c;
    }
    // Native restores result from true S8 before the chat singleton/callback.
    if (synchronized) result = Pointer(arguments[1]);
    QueueMessageNode_795610(sweep04::GetSingleton_79a9e0());
    return result;
}

void RosterOwnerPrefix::CompletePendingRoomJoin(void* result) {
    auto* const root = LobbyCore::Global();
    void* const initial = Pointer(Read(root, 0x40));
    if (initial == nullptr) return;
    using Report = void(void*, unsigned);
    auto* const report = reinterpret_cast<Report*>(Read(initial, 0x18));
    if (report != nullptr) {
        const unsigned context = Read(initial, 0x1c);
        report(result, context);
    }
    // The report callback may replace the current request. Retire that fresh
    // request, holding it through ReleasePayload and Release, then clear root.
    void* const held = Pointer(Read(root, 0x40));
    if (held != nullptr) {
        PendingRequest::ReleasePayload(held);
        memory::runtime::Release(held);
    }
    Write(root, 0x40, 0);
}

void RosterOwnerPrefix::CompleteRoomJoinIncoming(const volatile unsigned* arguments) {
    void* result = Pointer(arguments[1]);
    if (Read(result, 0x0c) == 0) {
        const char* const text = reinterpret_cast<const char*>(Read(result, 0x10));
        auto* const owner = reinterpret_cast<RosterOwnerPrefix*>(arguments[2]);
        auto* const session = &owner->member_08;
        ReadSessionLine_845290(session, text);
        result = SynchronizeJoinedRoom(session, arguments, result);
    }
    CompletePendingRoomJoin(result);
}

void RosterOwnerPrefix::CompleteRoomJoin(RosterOwnerPrefix* owner, void* result) {
    const volatile unsigned arguments[]{0, reinterpret_cast<unsigned>(result),
        reinterpret_cast<unsigned>(owner)};
    CompleteRoomJoinIncoming(arguments);
}

void RosterOwnerPrefix::RoomJoinReplyEntry(void*, void*, RosterOwnerPrefix*) {
    // Cdecl three words; the first is unused. Borrow the actual S8/S12 homes.
    asm volatile(
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-12\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-16\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-20\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "lea 20(%%ebp),%%eax\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "push %%eax\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,16\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\tret\n\t"
        : : [body] "i"(&RosterOwnerPrefix::CompleteRoomJoinIncoming) : "memory");
}
} // namespace nfs::net
NFS_BIND_CODE(0x0079aa50, nfs::net::RosterOwnerPrefix::RoomJoinReplyEntry);
NFS_DIAGNOSTIC_CODE(0x0079aa50, nfs::net::RosterOwnerPrefix::RoomJoinReplyEntry);
