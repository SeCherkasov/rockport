#include "core/hook.h"
#include "platform/imports.h"
#include "core/original.h"

// Import thunks of the network libraries: six bytes of
// `jmp DWORD PTR ds:<IAT slot>` each. Netbios is called through its thunk
// by the adapter status query 0x0083CBF0; WSACleanup's thunk has no caller
// (the socket shutdown, src/game/net/transport/socketshutdown.cpp, reads the same
// slot). The body reads the slot at every call and calls through it,
// stdcall, so the import clears the words as it does behind the original
// jump. Answers are kept word-wide so eax passes through untouched.

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00862110, 6 bytes. Netbios (NETAPI32, slot 0x008902DC): the NCB; the
// answer is a UCHAR return code in al, passed on as the whole eax. stdcall,
// one word.
using Netbios862110Fn = unsigned NFS_STDCALL(void* block);

unsigned NFS_STDCALL Netbios_862110(void* block) {
    return Global<Netbios862110Fn*>(NFS_IMPORT_AT(Netbios))(block);
}

// 0x008621C4, 6 bytes. WSACleanup (WS2_32, slot 0x00890468). stdcall, no
// words.
using Cleanup8621c4Fn = int NFS_STDCALL();

int NFS_STDCALL WSACleanup_8621c4() {
    return Global<Cleanup8621c4Fn*>(NFS_IMPORT_AT(WSACleanup))();
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00862110, nfs::net::Netbios_862110);
NFS_DIAGNOSTIC_CODE(0x00862110, nfs::net::Netbios_862110);
NFS_BIND_CODE(0x008621c4, nfs::net::WSACleanup_8621c4);
NFS_DIAGNOSTIC_CODE(0x008621c4, nfs::net::WSACleanup_8621c4);
