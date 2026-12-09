#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// A 'mesg' send with no PARM value: the session comes in esi and goes on
// to SendMessageText_83d010 (net/sendmessagetext.cpp) untouched, edi is
// zeroed for it. No reference to the body is left in the image. Belongs
// next to net/sendmessagetext.cpp.

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0083D010: the session in esi, PARM in edi, two stack words (PRIV,
// MESG), cdecl, no answer read.
NFS_PASS_ESI_EDI_CDECL_R(2, void, SendText_83d150,
                         (const char*, const char*, void*, void*),
                         0x0083d010u)

// 0x0083D150, 20 bytes. Sends `privilege` (ecx) with the message word at
// 0x0090D32C and no PARM (`xor edi,edi` at 0x0083D158) for the session in
// esi, which is never written here. edi is saved by the original; the
// thunk saves it as well.
void SendBody_83d150(const char* privilege, void* session) {
    SendText_83d150(privilege, Global<const char*>(NFS_AT(data_0090D32C)), session,
                    nullptr);
}

}  // namespace

// ecx and esi in, no stack words, bare `ret`, no answer.
NFS_TAKE_ECX_ESI_CDECL_R(0, void, Send_83d150,
                         ([[maybe_unused]] const char* privilege,
                          [[maybe_unused]] void* session),
                         SendBody_83d150)

}  // namespace nfs::net

NFS_BIND_CODE(0x0083d150, nfs::net::Send_83d150);
NFS_DIAGNOSTIC_CODE(0x0083d150, nfs::net::Send_83d150);
