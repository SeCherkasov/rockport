#include "game/net/transport/socket_subsystem.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/transport/ipv4_socket_address.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/net/transport/callback_registry.h"
#include "game/net/transport/socket_event_service.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
int QueryAdapterStatus_83cbf0(void* status);
namespace {

volatile unsigned& StateWord(unsigned address) {
    return *reinterpret_cast<volatile unsigned*>(address);
}

}  // namespace

int SocketSubsystem::Start() {
    auto& started = StateWord(NFS_AT(bss_009C3620));
    if (started != 0u) {
        return -1;
    }

    SocketEventService::Start(2);
    started = 1u;
    return LowerFlags();
}

int SocketSubsystem::Stop() {
    CallbackRegistry::Clear();
    SocketEventService::Stop();
    StateWord(NFS_AT(bss_009C3620)) = 0u;
    return 0;
}

int SocketSubsystem::RaiseFlags() {
    StateWord(NFS_AT(bss_009C3624)) = 1u;
    StateWord(NFS_AT(bss_009C3628)) = 1u;
    return 0;
}

int SocketSubsystem::LowerFlags() {
    StateWord(NFS_AT(bss_009C3624)) = 0u;
    StateWord(NFS_AT(bss_009C3628)) = 0u;
    return 0;
}

// 83CD40 reads only the first two cdecl arguments. The MAC query keeps
// the existing failed-adapter guard before publishing the first six bytes.
int SocketSubsystem::Query(SocketQuery key, void* hardwareAddress) {
    alignas(4) unsigned char report[0xf0];
    unsigned answer;

    if (key == SocketQuery::Open) {
        answer = StateWord(NFS_AT(bss_009C3620));
    } else if (StateWord(NFS_AT(bss_009C3620)) != 1u) {
        answer = 0xffffffffu;
    } else if (key == SocketQuery::Address) {
        answer = IPv4SocketAddress::LocalInterfaceHost();
    } else if (key == SocketQuery::Bound) {
        answer = 1u;
    } else if (key == SocketQuery::Connection) {
        answer = StateWord(NFS_AT(bss_009C3624)) != 0u ? 0x2b6f6e6cu : 0x2d647363u;
    } else if (key == SocketQuery::HardwareAddress) {
        if (QueryAdapterStatus_83cbf0(report) == 0) {
            unsigned char* const out = static_cast<unsigned char*>(hardwareAddress);
            *reinterpret_cast<unsigned*>(out) =
                *reinterpret_cast<const unsigned*>(report);
            *reinterpret_cast<unsigned short*>(out + 4) =
                *reinterpret_cast<const unsigned short*>(report + 4);
            answer = 1u;
        } else {
            answer = 0xffffffffu;
        }
    } else if (key == SocketQuery::Online) {
        answer = StateWord(NFS_AT(bss_009C3628));
    } else {
        answer = key == SocketQuery::Type ? 4u : 0xffffffffu;
    }

    ::nfs::runtime::StackCookie::CheckNative(::nfs::runtime::SecurityCookieWord());
    return static_cast<int>(answer);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083ccc0, nfs::net::SocketSubsystem::Start);
NFS_DIAGNOSTIC_CODE(0x0083ccc0, nfs::net::SocketSubsystem::Start);
NFS_BIND_CODE(0x0083cd10, nfs::net::SocketSubsystem::RaiseFlags);
NFS_DIAGNOSTIC_CODE(0x0083cd10, nfs::net::SocketSubsystem::RaiseFlags);
NFS_BIND_CODE(0x0083cd30, nfs::net::SocketSubsystem::LowerFlags);
NFS_DIAGNOSTIC_CODE(0x0083cd30, nfs::net::SocketSubsystem::LowerFlags);
NFS_BIND_CODE(0x0083ce70, nfs::net::SocketSubsystem::Stop);
NFS_DIAGNOSTIC_CODE(0x0083ce70, nfs::net::SocketSubsystem::Stop);
NFS_BIND_CODE(0x0083cd40, nfs::net::SocketSubsystem::Query);
NFS_DIAGNOSTIC_CODE(0x0083cd40, nfs::net::SocketSubsystem::Query);
