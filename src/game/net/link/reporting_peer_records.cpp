#include "game/net/link/reporting_runtime.h"
#include "game/net/sessions/reporting_session.h"
#include "game/net/sessions/reporting_session_roster.h"
#include "game/net/rooms/lobbycore.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/string/string.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
int FormatDollarHex_83ffa0(char*, const unsigned*);
void* FieldForTag_840c60(void*, unsigned);
}
namespace nfs::sweep13 { void* GetSingleton_796d30(); }

namespace nfs::net {
namespace {
template<class T> T& ReadGlobal(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
void EnterReporting() {
    thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_AT(bss_009B42B8)));
    platform::InterlockedIncrement(reinterpret_cast<void*>(NFS_AT(bss_009B42D4)));
}
void LeaveReporting() {
    platform::InterlockedDecrement(reinterpret_cast<void*>(NFS_AT(bss_009B42D4)));
    thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_AT(bss_009B42B8)));
}
void* Service(void* self) {
    return static_cast<volatile ReportingRuntimePrefix*>(self)->field_00;
}
}

void ReportingRuntime::BuildLocalRecord(ReportingPeerRecord& record, bool offline) {
    if (offline) {
        const unsigned word = ReadGlobal<unsigned>(NFS_AT(bss_009B417C));
        record.first = word;
        record.second = word;
        FormatDollarHex_83ffa0(reinterpret_cast<char*>(NFS_AT(bss_009B4BA0)),
                              reinterpret_cast<const unsigned*>(NFS_AT(bss_009B417C)));
        CopyWords(record.block, reinterpret_cast<void*>(NFS_AT(bss_009B4BA0)), 0x10u);
        auto* const owner = static_cast<unsigned char*>(ReadGlobal<void*>(NFS_AT(bss_0091CF90))) + 0x134;
        str::Copy(record.name, frontend::SelectedIdentityStorage(owner));
    } else {
        sweep13::GetSingleton_796d30();
        void* const list = At<void*>(LobbyCore::Global(), 0x38);
        void* object;
        if (list == nullptr) object = Opaque<void*>(nullptr);
        else object = FieldForTag_840c60(At<void*>(LobbyCore::Global(), 0x38), 0x73656c66u);
        record.first = At<unsigned>(object, 0x20);
        record.second = At<unsigned>(object, 0x220);
        CopyWords(record.block, static_cast<unsigned char*>(object) + 0x1e0, 0x10u);
        str::Copy(record.name, static_cast<const char*>(object) + 8);
    }
}

void ReportingRuntime::SubmitLocalIncoming(void* self, const volatile unsigned* input) {
    EnterReporting();
    ReportingRuntime::Announce(static_cast<ReportingRuntimePrefix*>(self));
    ReportingPeerRecord record;
    const bool offline = ReadGlobal<int>(NFS_AT(bss_00926064)) != 0;
    BuildLocalRecord(record, offline);
    ReportingSession::SetProperty(static_cast<ReportingSession*>(Service(self)), 0x74797065u, 1, 0, nullptr);
    const unsigned mode = input[0];
    ReportingSession::OpenLocal(static_cast<ReportingSession*>(Service(self)), &record, 1, mode);
    LeaveReporting();
}

void ReportingRuntime::SubmitPairedIncoming(void* self, const volatile unsigned* input) {
    EnterReporting();
    ReportingRuntime::Announce(static_cast<ReportingRuntimePrefix*>(self));
    ReportingPeerRecord pair[2];
    const bool offline = ReadGlobal<int>(NFS_AT(bss_00926064)) != 0;
    CopyWords(&pair[0], reinterpret_cast<const void*>(input[0]), 0x22u);
    BuildLocalRecord(pair[1], offline);
    ReportingSession::SetProperty(static_cast<ReportingSession*>(Service(self)), 0x74797065u, 1, 0, nullptr);
    const unsigned mode = input[1];
    ReportingSession::OpenPaired(static_cast<ReportingSession*>(Service(self)), &pair[0], 2, mode);
    LeaveReporting();
}

void ReportingRuntime::PostIncoming(void* self, const volatile unsigned* input) {
    EnterReporting();
    auto* const owner = static_cast<unsigned char*>(ReadGlobal<void*>(NFS_AT(bss_0091CF90))) + 0x134;
    const char* const name = frontend::SelectedIdentityStorage(owner);
    auto* const record = reinterpret_cast<const ReportingPeerRecord*>(input[0]);
    if (str::Compare(record->name, name) != 0)
        ReportingSessionRoster::Append(static_cast<ReportingSession*>(Service(self)), record);
    LeaveReporting();
}

__attribute__((naked, noipa))
void NFS_THISCALL ReportingRuntime::SubmitLocalPeer(void*, unsigned, unsigned) {
    __asm__ volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [body] "i"(&ReportingRuntime::SubmitLocalIncoming) : "memory");
}
__attribute__((naked, noipa))
void NFS_THISCALL ReportingRuntime::SubmitPairedPeer(void*, const void*, unsigned, unsigned) {
    __asm__ volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
        : : [body] "i"(&ReportingRuntime::SubmitPairedIncoming) : "memory");
}
__attribute__((naked, noipa))
void NFS_THISCALL ReportingRuntime::PostPeerRecord(void*, const void*) {
    __asm__ volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&ReportingRuntime::PostIncoming) : "memory");
}
} // namespace nfs::net

NFS_BIND_CODE(0x0079a220, nfs::net::ReportingRuntime::SubmitLocalPeer);
NFS_DIAGNOSTIC_CODE(0x0079a220, nfs::net::ReportingRuntime::SubmitLocalPeer);
NFS_BIND_CODE(0x0079a350, nfs::net::ReportingRuntime::SubmitPairedPeer);
NFS_DIAGNOSTIC_CODE(0x0079a350, nfs::net::ReportingRuntime::SubmitPairedPeer);
NFS_BIND_CODE(0x0078c1d0, nfs::net::ReportingRuntime::PostPeerRecord);
NFS_DIAGNOSTIC_CODE(0x0078c1d0, nfs::net::ReportingRuntime::PostPeerRecord);
