#pragma once

#include "core/original.h"

namespace nfs::net {

// These are the typed entry points to the platform's replaceable socket imports.
int NFS_STDCALL WSAGetLastError_862116();
void* NFS_STDCALL WSACreateEvent_86211c();
int NFS_STDCALL SetSockOpt_862122(unsigned socket, int level, int name,
                                 const char* value, int length);
int NFS_STDCALL IoctlSocket_862128(unsigned socket, long command,
                                  unsigned long* argument);
unsigned NFS_STDCALL Socket_86212e(int family, int type, int protocol);
int NFS_STDCALL WSARecv_86213a(unsigned socket, void* buffers, unsigned count,
                              unsigned* received, unsigned* flags,
                              void* overlapped, void* completion);
int NFS_STDCALL WSARecvFrom_862140(unsigned socket, void* buffers, unsigned count,
                                  unsigned* received, unsigned* flags,
                                  void* from, int* fromLength, void* overlapped,
                                  void* completion);
int NFS_STDCALL GetSockOpt_8621ca(unsigned socket, int level, int name,
                                 char* value, int* length);

}  // namespace nfs::net
