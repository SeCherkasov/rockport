#include "game/net/transport/socketrecordprefix.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/transport/socket_address_configuration.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
int NFS_STDCALL Connect_862176(unsigned socket, const void* address, int length);
int NFS_STDCALL Shutdown_862164(unsigned socket, int how);
int NFS_STDCALL CloseSocket_86215e(unsigned socket);

namespace {
struct __attribute__((packed, may_alias)) DirectionWord { volatile unsigned short value; };
}

// 84B000 samples the cookie, S12, S4, then S8 before its first callback.
// The packet belongs to this front, independently of the physical original cells.
int SocketRecordPrefix::Connect(SocketRecordPrefix*, const void*, int) {
    asm volatile("pushl %[cookie]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[held]\n\taddl $16,%%esp\n\t"
        ".cfi_adjust_cfa_offset -16\n\tret"
        :: [cookie] "m" (NFS_SECURITY_COOKIE_MEMORY), [held] "i" (&ConnectHeld)
        : "eax", "ecx", "edx", "memory", "cc");
}

int SocketRecordPrefix::ConnectHeld(const void* address, SocketRecordPrefix* record,
                                    int length, unsigned cookie) {
    unsigned char scratch[16];
    static_cast<volatile SocketRecordPrefix*>(record)->unk_14[0] = 0;
    const void* const rewritten = SocketAddressConfiguration::Rewrite(address, scratch);
    // Native 84B028 observes the handle after Rewrite; length was already held.
    const unsigned handle = static_cast<volatile SocketRecordPrefix*>(record)->socket;
    const int result = Connect_862176(handle, rewritten, length);
    const int mapped = MapOperationReply(result);
    if (mapped == 0) SignalBoundSocket(record);
    ::nfs::runtime::StackCookie::CheckNative(cookie);
    return mapped;
}

// 84AF90 updates only the low direction word, and passes the complete how.
int SocketRecordPrefix::ShutdownDirections(SocketRecordPrefix* record, int how) {
    auto* const directions = reinterpret_cast<DirectionWord*>(
        reinterpret_cast<unsigned char*>(record) + 0x16);
    directions->value = static_cast<unsigned short>(directions->value | how);
    const unsigned handle = static_cast<volatile SocketRecordPrefix*>(record)->socket;
    Shutdown_862164(handle, how);
    return 0;
}

// 84AF46 holds the handle before Retire invalidates record+18.
int SocketRecordPrefix::Close(SocketRecordPrefix* record) {
    const unsigned handle = static_cast<volatile SocketRecordPrefix*>(record)->socket;
    if (Retire(record) < 0) return -1;
    Shutdown_862164(handle, 2);
    CloseSocket_86215e(handle);
    return 0;
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0084b000, nfs::net::SocketRecordPrefix::Connect);
NFS_DIAGNOSTIC_CODE(0x0084b000, nfs::net::SocketRecordPrefix::Connect);
NFS_BIND_CODE(0x0084af90, nfs::net::SocketRecordPrefix::ShutdownDirections);
NFS_DIAGNOSTIC_CODE(0x0084af90, nfs::net::SocketRecordPrefix::ShutdownDirections);
NFS_BIND_CODE(0x0084af40, nfs::net::SocketRecordPrefix::Close);
NFS_DIAGNOSTIC_CODE(0x0084af40, nfs::net::SocketRecordPrefix::Close);
