#include "game/net/link/reporting_runtime.h"
#include "game/net/sessions/reporting_sessions.h"
#include "game/net/rooms/lobbycore.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::sweep13 { void* GetSingleton_796d30(); }
namespace nfs::net {
int FormatDollarHex_83ffa0(char*, const unsigned*);
void* FieldForTag_840c60(void*, unsigned);
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Read(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
void* LobbyChannel() {
    return reinterpret_cast<void*>(Read(reinterpret_cast<unsigned>(LobbyCore::Global()) + 0x38u));
}
} // namespace

unsigned ReportingRuntime::AnnounceIncoming(ReportingRuntimePrefix* runtime,
                                           unsigned incomingReply) {
    auto& fields = *static_cast<volatile ReportingRuntimePrefix*>(runtime);
    const unsigned announced = fields.field_10;
    // Native MOV AL preserves the caller's upper EAX on this early path.
    if (announced != 0) return (incomingReply & 0xffffff00u) | announced;

    const unsigned offline = Read(NFS_AT(bss_00926064));
    const unsigned member = Read(NFS_AT(bss_0091CF90)) + 0x134u;
    unsigned reply;
    if (offline != 0) {
        auto* const text = reinterpret_cast<char*>(NFS_AT(bss_009B4BA0));
        FormatDollarHex_83ffa0(text,
            reinterpret_cast<const unsigned*>(NFS_AT(bss_009B417C)));
        const char* const name = frontend::SelectedIdentityStorage(
            reinterpret_cast<void*>(member));
        void* const service = fields.field_00;
        reply = std::bit_cast<unsigned>(ReportingSessions::Start(service, name, text));
    } else {
        sweep13::GetSingleton_796d30();
        unsigned record = 0;
        if (LobbyChannel() != nullptr) {
            void* const channel = LobbyChannel();
            record = reinterpret_cast<unsigned>(FieldForTag_840c60(channel, 0x73656c66u));
        }
        // Native keeps the wrapped address additions even for a null record.
        const void* const setup = reinterpret_cast<const void*>(record + 0x1e0u);
        const char* const name = reinterpret_cast<const char*>(record + 8u);
        void* const service = fields.field_00;
        reply = std::bit_cast<unsigned>(ReportingSessions::Start(service, name, setup));
    }
    // Publication follows Start even if that operation reports failure.
    fields.field_10 = 1;
    return reply;
}

unsigned NFS_THISCALL ReportingRuntime::Announce(ReportingRuntimePrefix*) {
    asm volatile("push %%eax\n\tpush %%ecx\n\tcall %c[body]\n\t"
        "add $8,%%esp\n\tret"
        : : [body] "i"(&AnnounceIncoming) : "memory");
}
} // namespace nfs::net
NFS_BIND_CODE(0x00798bc0, nfs::net::ReportingRuntime::Announce);
NFS_DIAGNOSTIC_CODE(0x00798bc0, nfs::net::ReportingRuntime::Announce);
