#include "game/net/platform/socket_imports.h"
#include "platform/imports.h"
#include "core/hook.h"
#include "core/original.h"

// Import thunks of WS2_32.dll the socket layer calls (net/socket.cpp,
// net/socketops.cpp, net/socketpump.cpp, net/localaddress.cpp and their
// neighbours): six bytes of `jmp DWORD PTR ds:<IAT slot>` each. The body
// reads the slot at every call and calls through it with the import's
// documented arguments, all stdcall (WSAAPI), so the import clears the
// words exactly as it does behind the original jump. Arities were checked
// against the `ret N` of each export. Whatever a neighbour put into a slot
// is what gets called.

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00862116, 6 bytes. WSAGetLastError (slot 0x00890470). stdcall, no
// words, bare `ret`.
using WSAGetLastError862116Fn = int NFS_STDCALL();

int NFS_STDCALL WSAGetLastError_862116() {
    return Global<WSAGetLastError862116Fn*>(NFS_IMPORT_AT(WSAGetLastError))();
}

// 0x0086211C, 6 bytes. WSACreateEvent (slot 0x00890474). stdcall, no words,
// bare `ret`.
using WSACreateEvent86211cFn = void* NFS_STDCALL();

void* NFS_STDCALL WSACreateEvent_86211c() {
    return Global<WSACreateEvent86211cFn*>(NFS_IMPORT_AT(WSACreateEvent))();
}

// 0x00862122, 6 bytes. setsockopt (slot 0x00890478). stdcall, five words,
// `ret 0x14`.
using SetSockOpt862122Fn = int NFS_STDCALL(unsigned socket, int level,
                                           int name, const char* value,
                                           int length);

int NFS_STDCALL SetSockOpt_862122(unsigned socket, int level, int name,
                                  const char* value, int length) {
    return Global<SetSockOpt862122Fn*>(NFS_IMPORT_AT(setsockopt))(socket, level, name, value,
        length);
}

// 0x00862128, 6 bytes. ioctlsocket (slot 0x00890484). stdcall, three words,
// `ret 0xC`.
using IoctlSocket862128Fn = int NFS_STDCALL(unsigned socket, long command,
                                            unsigned long* argument);

int NFS_STDCALL IoctlSocket_862128(unsigned socket, long command,
                                   unsigned long* argument) {
    return Global<IoctlSocket862128Fn*>(NFS_IMPORT_AT(ioctlsocket))(socket, command, argument);
}

// 0x0086212E, 6 bytes. socket (slot 0x0089047C). stdcall, three words, 
// `ret 0xC`.
using Socket86212eFn = unsigned NFS_STDCALL(int family, int type, int protocol);

unsigned NFS_STDCALL Socket_86212e(int family, int type, int protocol) {
    return Global<Socket86212eFn*>(NFS_IMPORT_AT(socket))(family, type, protocol);
}

// 0x00862134, 6 bytes. WSACloseEvent (slot 0x00890480). stdcall, one word,
// `ret 0x4`.
using WSACloseEvent862134Fn = int NFS_STDCALL(void* event);

int NFS_STDCALL WSACloseEvent_862134(void* event) {
    return Global<WSACloseEvent862134Fn*>(NFS_IMPORT_AT(WSACloseEvent))(event);
}

// 0x0086213A, 6 bytes. WSARecv (slot 0x00890488). stdcall, seven words,
// `ret 0x1C`.
using WSARecv86213aFn = int NFS_STDCALL(unsigned socket, void* buffers,
                                        unsigned count, unsigned* received,
                                        unsigned* flags, void* overlapped,
                                        void* completion);

int NFS_STDCALL WSARecv_86213a(unsigned socket, void* buffers, unsigned count,
                               unsigned* received, unsigned* flags,
                               void* overlapped, void* completion) {
    return Global<WSARecv86213aFn*>(NFS_IMPORT_AT(WSARecv))(socket, buffers, count,
        received, flags, overlapped, completion);
}

// 0x00862140, 6 bytes. WSARecvFrom (slot 0x0089048C). stdcall, nine words,
// `ret 0x24`.
using WSARecvFrom862140Fn = int NFS_STDCALL(unsigned socket, void* buffers,
                                            unsigned count, unsigned* received,
                                            unsigned* flags, void* from,
                                            int* from_length, void* overlapped,
                                            void* completion);

int NFS_STDCALL WSARecvFrom_862140(unsigned socket, void* buffers,
                                   unsigned count, unsigned* received,
                                   unsigned* flags, void* from,
                                   int* from_length, void* overlapped,
                                   void* completion) {
    return Global<WSARecvFrom862140Fn*>(NFS_IMPORT_AT(WSARecvFrom))(socket, buffers, count,
        received, flags, from, from_length, overlapped, completion);
}

// 0x00862146, 6 bytes. WSAResetEvent (slot 0x008904A0). stdcall, one word,
// `ret 0x4`.
using WSAResetEvent862146Fn = int NFS_STDCALL(void* event);

int NFS_STDCALL WSAResetEvent_862146(void* event) {
    return Global<WSAResetEvent862146Fn*>(NFS_IMPORT_AT(WSAResetEvent))(event);
}

// 0x0086214C, 6 bytes. WSAWaitForMultipleEvents (slot 0x0089049C). stdcall,
// five words, `ret 0x14`.
using WSAWaitForMultipleEvents86214cFn =
    unsigned NFS_STDCALL(unsigned count, void* const* events, int wait_all,
                         unsigned timeout, int alertable);

unsigned NFS_STDCALL WSAWaitForMultipleEvents_86214c(unsigned count,
                                                     void* const* events,
                                                     int wait_all,
                                                     unsigned timeout,
                                                     int alertable) {
    return Global<WSAWaitForMultipleEvents86214cFn*>(NFS_IMPORT_AT(WSAWaitForMultipleEvents))(count,
        events, wait_all, timeout, alertable);
}

// 0x00862152, 6 bytes. WSAGetOverlappedResult (slot 0x00890498). stdcall,
// five words, `ret 0x14`.
using WSAGetOverlappedResult862152Fn = int NFS_STDCALL(unsigned socket,
                                                       void* overlapped,
                                                       unsigned* transferred,
                                                       int wait,
                                                       unsigned* flags);

int NFS_STDCALL WSAGetOverlappedResult_862152(unsigned socket,
                                              void* overlapped,
                                              unsigned* transferred, int wait,
                                              unsigned* flags) {
    return Global<WSAGetOverlappedResult862152Fn*>(NFS_IMPORT_AT(WSAGetOverlappedResult))(socket,
        overlapped, transferred, wait, flags);
}

// 0x00862158, 6 bytes. WSAStartup (slot 0x00890494). stdcall, two words
// (the WORD version takes a full slot), `ret 0x8`.
using WSAStartup862158Fn = int NFS_STDCALL(unsigned version, void* data);

int NFS_STDCALL WSAStartup_862158(unsigned version, void* data) {
    return Global<WSAStartup862158Fn*>(NFS_IMPORT_AT(WSAStartup))(version, data);
}

// 0x0086215E, 6 bytes. closesocket (slot 0x00890490). stdcall, one word,
// `ret 0x4`.
using CloseSocket86215eFn = int NFS_STDCALL(unsigned socket);

int NFS_STDCALL CloseSocket_86215e(unsigned socket) {
    return Global<CloseSocket86215eFn*>(NFS_IMPORT_AT(closesocket))(socket);
}

// 0x00862164, 6 bytes. shutdown (slot 0x00890428). stdcall, two words, 
// `ret 0x8`.
using Shutdown862164Fn = int NFS_STDCALL(unsigned socket, int how);

int NFS_STDCALL Shutdown_862164(unsigned socket, int how) {
    return Global<Shutdown862164Fn*>(NFS_IMPORT_AT(shutdown))(socket, how);
}

// 0x0086216A, 6 bytes. WSASetEvent (slot 0x0089042C). stdcall, one word,
// `ret 0x4`.
using WSASetEvent86216aFn = int NFS_STDCALL(void* event);

int NFS_STDCALL WSASetEvent_86216a(void* event) {
    return Global<WSASetEvent86216aFn*>(NFS_IMPORT_AT(WSASetEvent))(event);
}

// 0x00862170, 6 bytes. bind (slot 0x00890430). stdcall, three words, 
// `ret 0xC`.
using Bind862170Fn = int NFS_STDCALL(unsigned socket, const void* name,
                                     int length);

int NFS_STDCALL Bind_862170(unsigned socket, const void* name, int length) {
    return Global<Bind862170Fn*>(NFS_IMPORT_AT(bind))(socket, name, length);
}

// 0x00862176, 6 bytes. connect (slot 0x00890434). stdcall, three words,
// `ret 0xC`.
using Connect862176Fn = int NFS_STDCALL(unsigned socket, const void* name,
                                        int length);

int NFS_STDCALL Connect_862176(unsigned socket, const void* name, int length) {
    return Global<Connect862176Fn*>(NFS_IMPORT_AT(connect))(socket, name, length);
}

// 0x0086217C, 6 bytes. listen (slot 0x00890438). stdcall, two words, 
// `ret 0x8`.
using Listen86217cFn = int NFS_STDCALL(unsigned socket, int backlog);

int NFS_STDCALL Listen_86217c(unsigned socket, int backlog) {
    return Global<Listen86217cFn*>(NFS_IMPORT_AT(listen))(socket, backlog);
}

// 0x00862182, 6 bytes. accept (slot 0x0089043C). stdcall, three words, 
// `ret 0xC`.
using Accept862182Fn = unsigned NFS_STDCALL(unsigned socket, void* address,
                                            int* length);

unsigned NFS_STDCALL Accept_862182(unsigned socket, void* address,
                                   int* length) {
    return Global<Accept862182Fn*>(NFS_IMPORT_AT(accept))(socket, address, length);
}

// 0x00862188, 6 bytes. sendto (slot 0x00890440). stdcall, six words, 
// `ret 0x18`.
using SendTo862188Fn = int NFS_STDCALL(unsigned socket, const char* buffer,
                                       int length, int flags, const void* to,
                                       int to_length);

int NFS_STDCALL SendTo_862188(unsigned socket, const char* buffer, int length,
                              int flags, const void* to, int to_length) {
    return Global<SendTo862188Fn*>(NFS_IMPORT_AT(sendto))(socket, buffer, length, flags,
        to, to_length);
}

// 0x0086218E, 6 bytes. send (slot 0x00890444). stdcall, four words, 
// `ret 0x10`.
using Send86218eFn = int NFS_STDCALL(unsigned socket, const char* buffer,
                                     int length, int flags);

int NFS_STDCALL Send_86218e(unsigned socket, const char* buffer, int length,
                            int flags) {
    return Global<Send86218eFn*>(NFS_IMPORT_AT(send))(socket, buffer, length, flags);
}

// 0x00862194, 6 bytes. recv (slot 0x00890448). stdcall, four words, 
// `ret 0x10`.
using Recv862194Fn = int NFS_STDCALL(unsigned socket, char* buffer, int length,
                                     int flags);

int NFS_STDCALL Recv_862194(unsigned socket, char* buffer, int length,
                            int flags) {
    return Global<Recv862194Fn*>(NFS_IMPORT_AT(recv))(socket, buffer, length, flags);
}

// 0x0086219A, 6 bytes. recvfrom (slot 0x0089044C). stdcall, six words, 
// `ret 0x18`.
using RecvFrom86219aFn = int NFS_STDCALL(unsigned socket, char* buffer,
                                         int length, int flags, void* from,
                                         int* from_length);

int NFS_STDCALL RecvFrom_86219a(unsigned socket, char* buffer, int length,
                                int flags, void* from, int* from_length) {
    return Global<RecvFrom86219aFn*>(NFS_IMPORT_AT(recvfrom))(socket, buffer, length,
        flags, from, from_length);
}

// 0x008621A0, 6 bytes. select (slot 0x00890450). stdcall, five words, 
// `ret 0x14`.
using Select8621a0Fn = int NFS_STDCALL(int count, void* reads, void* writes,
                                       void* errors, const void* timeout);

int NFS_STDCALL Select_8621a0(int count, void* reads, void* writes,
                              void* errors, const void* timeout) {
    return Global<Select8621a0Fn*>(NFS_IMPORT_AT(select))(count, reads, writes, errors,
        timeout);
}

// 0x008621A6, 6 bytes. getpeername (slot 0x00890454). stdcall, three words,
// `ret 0xC`.
using GetPeerName8621a6Fn = int NFS_STDCALL(unsigned socket, void* name,
                                            int* length);

int NFS_STDCALL GetPeerName_8621a6(unsigned socket, void* name, int* length) {
    return Global<GetPeerName8621a6Fn*>(NFS_IMPORT_AT(getpeername))(socket, name, length);
}

// 0x008621AC, 6 bytes. getsockname (slot 0x00890458). stdcall, three words,
// `ret 0xC`.
using GetSockName8621acFn = int NFS_STDCALL(unsigned socket, void* name,
                                            int* length);

int NFS_STDCALL GetSockName_8621ac(unsigned socket, void* name, int* length) {
    return Global<GetSockName8621acFn*>(NFS_IMPORT_AT(getsockname))(socket, name, length);
}

// 0x008621B2, 6 bytes. gethostbyname (slot 0x0089045C). stdcall, one word,
// `ret 0x4`.
using GetHostByName8621b2Fn = void* NFS_STDCALL(const char* name);

void* NFS_STDCALL GetHostByName_8621b2(const char* name) {
    return Global<GetHostByName8621b2Fn*>(NFS_IMPORT_AT(gethostbyname))(name);
}

// 0x008621B8, 6 bytes. gethostname (slot 0x00890460). stdcall, two words,
// `ret 0x8`.
using GetHostName8621b8Fn = int NFS_STDCALL(char* name, int length);

int NFS_STDCALL GetHostName_8621b8(char* name, int length) {
    return Global<GetHostName8621b8Fn*>(NFS_IMPORT_AT(gethostname))(name, length);
}

// 0x008621BE, 6 bytes. WSAIoctl (slot 0x00890464). stdcall, nine words,
// `ret 0x24`.
using WSAIoctl8621beFn = int NFS_STDCALL(unsigned socket, unsigned code,
                                         void* in, unsigned in_size, void* out,
                                         unsigned out_size, unsigned* returned,
                                         void* overlapped, void* completion);

int NFS_STDCALL WSAIoctl_8621be(unsigned socket, unsigned code, void* in,
                                unsigned in_size, void* out, unsigned out_size,
                                unsigned* returned, void* overlapped,
                                void* completion) {
    return Global<WSAIoctl8621beFn*>(NFS_IMPORT_AT(WSAIoctl))(socket, code, in, in_size,
        out, out_size, returned, overlapped, completion);
}

// 0x008621CA, 6 bytes. getsockopt (slot 0x0089046C). stdcall, five words,
// `ret 0x14`.
using GetSockOpt8621caFn = int NFS_STDCALL(unsigned socket, int level,
                                           int name, char* value, int* length);

int NFS_STDCALL GetSockOpt_8621ca(unsigned socket, int level, int name,
                                  char* value, int* length) {
    return Global<GetSockOpt8621caFn*>(NFS_IMPORT_AT(getsockopt))(socket, level, name, value,
        length);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00862116, nfs::net::WSAGetLastError_862116);
NFS_DIAGNOSTIC_CODE(0x00862116, nfs::net::WSAGetLastError_862116);
NFS_BIND_CODE(0x0086211c, nfs::net::WSACreateEvent_86211c);
NFS_DIAGNOSTIC_CODE(0x0086211c, nfs::net::WSACreateEvent_86211c);
NFS_BIND_CODE(0x00862122, nfs::net::SetSockOpt_862122);
NFS_DIAGNOSTIC_CODE(0x00862122, nfs::net::SetSockOpt_862122);
NFS_BIND_CODE(0x00862128, nfs::net::IoctlSocket_862128);
NFS_DIAGNOSTIC_CODE(0x00862128, nfs::net::IoctlSocket_862128);
NFS_BIND_CODE(0x0086212e, nfs::net::Socket_86212e);
NFS_DIAGNOSTIC_CODE(0x0086212e, nfs::net::Socket_86212e);
NFS_BIND_CODE(0x00862134, nfs::net::WSACloseEvent_862134);
NFS_DIAGNOSTIC_CODE(0x00862134, nfs::net::WSACloseEvent_862134);
NFS_BIND_CODE(0x0086213a, nfs::net::WSARecv_86213a);
NFS_DIAGNOSTIC_CODE(0x0086213a, nfs::net::WSARecv_86213a);
NFS_BIND_CODE(0x00862140, nfs::net::WSARecvFrom_862140);
NFS_DIAGNOSTIC_CODE(0x00862140, nfs::net::WSARecvFrom_862140);
NFS_BIND_CODE(0x00862146, nfs::net::WSAResetEvent_862146);
NFS_DIAGNOSTIC_CODE(0x00862146, nfs::net::WSAResetEvent_862146);
NFS_BIND_CODE(0x0086214c, nfs::net::WSAWaitForMultipleEvents_86214c);
NFS_DIAGNOSTIC_CODE(0x0086214c, nfs::net::WSAWaitForMultipleEvents_86214c);
NFS_BIND_CODE(0x00862152, nfs::net::WSAGetOverlappedResult_862152);
NFS_DIAGNOSTIC_CODE(0x00862152, nfs::net::WSAGetOverlappedResult_862152);
NFS_BIND_CODE(0x00862158, nfs::net::WSAStartup_862158);
NFS_DIAGNOSTIC_CODE(0x00862158, nfs::net::WSAStartup_862158);
NFS_BIND_CODE(0x0086215e, nfs::net::CloseSocket_86215e);
NFS_DIAGNOSTIC_CODE(0x0086215e, nfs::net::CloseSocket_86215e);
NFS_BIND_CODE(0x00862164, nfs::net::Shutdown_862164);
NFS_DIAGNOSTIC_CODE(0x00862164, nfs::net::Shutdown_862164);
NFS_BIND_CODE(0x0086216a, nfs::net::WSASetEvent_86216a);
NFS_DIAGNOSTIC_CODE(0x0086216a, nfs::net::WSASetEvent_86216a);
NFS_BIND_CODE(0x00862170, nfs::net::Bind_862170);
NFS_DIAGNOSTIC_CODE(0x00862170, nfs::net::Bind_862170);
NFS_BIND_CODE(0x00862176, nfs::net::Connect_862176);
NFS_DIAGNOSTIC_CODE(0x00862176, nfs::net::Connect_862176);
NFS_BIND_CODE(0x0086217c, nfs::net::Listen_86217c);
NFS_DIAGNOSTIC_CODE(0x0086217c, nfs::net::Listen_86217c);
NFS_BIND_CODE(0x00862182, nfs::net::Accept_862182);
NFS_DIAGNOSTIC_CODE(0x00862182, nfs::net::Accept_862182);
NFS_BIND_CODE(0x00862188, nfs::net::SendTo_862188);
NFS_DIAGNOSTIC_CODE(0x00862188, nfs::net::SendTo_862188);
NFS_BIND_CODE(0x0086218e, nfs::net::Send_86218e);
NFS_DIAGNOSTIC_CODE(0x0086218e, nfs::net::Send_86218e);
NFS_BIND_CODE(0x00862194, nfs::net::Recv_862194);
NFS_DIAGNOSTIC_CODE(0x00862194, nfs::net::Recv_862194);
NFS_BIND_CODE(0x0086219a, nfs::net::RecvFrom_86219a);
NFS_DIAGNOSTIC_CODE(0x0086219a, nfs::net::RecvFrom_86219a);
NFS_BIND_CODE(0x008621a0, nfs::net::Select_8621a0);
NFS_DIAGNOSTIC_CODE(0x008621a0, nfs::net::Select_8621a0);
NFS_BIND_CODE(0x008621a6, nfs::net::GetPeerName_8621a6);
NFS_DIAGNOSTIC_CODE(0x008621a6, nfs::net::GetPeerName_8621a6);
NFS_BIND_CODE(0x008621ac, nfs::net::GetSockName_8621ac);
NFS_DIAGNOSTIC_CODE(0x008621ac, nfs::net::GetSockName_8621ac);
NFS_BIND_CODE(0x008621b2, nfs::net::GetHostByName_8621b2);
NFS_DIAGNOSTIC_CODE(0x008621b2, nfs::net::GetHostByName_8621b2);
NFS_BIND_CODE(0x008621b8, nfs::net::GetHostName_8621b8);
NFS_DIAGNOSTIC_CODE(0x008621b8, nfs::net::GetHostName_8621b8);
NFS_BIND_CODE(0x008621be, nfs::net::WSAIoctl_8621be);
NFS_DIAGNOSTIC_CODE(0x008621be, nfs::net::WSAIoctl_8621be);
NFS_BIND_CODE(0x008621ca, nfs::net::GetSockOpt_8621ca);
NFS_DIAGNOSTIC_CODE(0x008621ca, nfs::net::GetSockOpt_8621ca);
