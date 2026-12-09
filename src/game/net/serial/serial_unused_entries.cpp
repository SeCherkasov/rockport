#include "game/net/serial/serial_transport.h"
#include "game/net/serial/tapi_session.h"
#include "core/hook.h"
namespace nfs::net {
__attribute__((naked)) void SerialTransport::UnusedOperation() { __asm__ volatile("ret"); }
__attribute__((naked)) void SerialTransport::UnusedInfo() { __asm__ volatile("ret"); }
__attribute__((naked)) void TapiSession::UnusedOperation() { __asm__ volatile("ret"); }
__attribute__((naked)) void TapiSession::UnusedInfo() { __asm__ volatile("ret"); }
__attribute__((naked)) int SerialTransport::Disconnect(void*) {
    __asm__ volatile("jmp %c0" : : "i"(&SerialTransport::Stop));
}
} // namespace nfs::net
NFS_BIND_CODE(0x00857d90,nfs::net::SerialTransport::UnusedOperation);
NFS_BIND_CODE(0x00857c40,nfs::net::SerialTransport::UnusedInfo);
NFS_BIND_CODE(0x0084dcc0,nfs::net::TapiSession::UnusedOperation);
NFS_BIND_CODE(0x0084daa0,nfs::net::TapiSession::UnusedInfo);
NFS_BIND_CODE(0x008582d0,nfs::net::SerialTransport::Disconnect);
NFS_DIAGNOSTIC_CODE(0x00857d90,nfs::net::SerialTransport::UnusedOperation);
NFS_DIAGNOSTIC_CODE(0x00857c40,nfs::net::SerialTransport::UnusedInfo);
NFS_DIAGNOSTIC_CODE(0x0084dcc0,nfs::net::TapiSession::UnusedOperation);
NFS_DIAGNOSTIC_CODE(0x0084daa0,nfs::net::TapiSession::UnusedInfo);
NFS_DIAGNOSTIC_CODE(0x008582d0,nfs::net::SerialTransport::Disconnect);
