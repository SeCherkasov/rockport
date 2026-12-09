#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Two more fronts of the 'mesg' poster 0x0083D010 (SendMessageText_83d010,
// net/sendmessagetext.cpp), which takes the session in esi and the PARM
// text in edi besides its two stack words. The tag strings come from the
// name table at 0x0090D318 ("[CHAL]") and 0x0090D320 ("[BLCK]"). Placed
// with the other fronts: net/sendmessagetext.cpp, net/ebchallenge.cpp and
// the InitFromGlobal shape (net/initfromglobal.cpp, with copies in
// frontend/callwithrest.cpp and dead/calltableslot.cpp).

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0083D010: the peer word and the tag on the stack, the session in esi
// and the text in edi (first reads 0x0083D022 and 0x0083D05E); the fronts
// below read nothing back.
NFS_PASS_ESI_EDI_CDECL_R(2, void, SendMesg_83d1b0Call,
                         ([[maybe_unused]] const char* peer,
                          [[maybe_unused]] const char* tag,
                          [[maybe_unused]] void* session,
                          [[maybe_unused]] const char* text),
                         0x0083d010u)

// 0x0083D1B0, 16 bytes. The peer arrives in ecx, the session in esi and
// the text in edi -- this body writes none of them, it only hands them on
// -- and goes out with the "[CHAL]" tag. No call site is left in the
// image. cdecl, no stack words, bare `ret`.
void ChallengeBody_83d1b0(const char* peer, void* session,
                          const char* text) {
    SendMesg_83d1b0Call(peer, Global<const char*>(NFS_AT(data_0090D318)), session,
                        text);
}

}  // namespace

// 0x0083D990, 43 bytes. When the state at +0x28 is 2 the text at +0x2C
// goes out as "[BLCK]" with no PARM text (edi 0), the state is cleared and
// the text emptied. Called by HandlePeerMessage_790f90 at 0x007911B4.
// cdecl, one word, bare `ret`.
void DropBlock_83d990(void* session) {
    if (At<int>(session, 0x28) == 2) {
        char* const peer = &At<char>(session, 0x2c);
        SendMesg_83d1b0Call(peer, Global<const char*>(NFS_AT(data_0090D320)), session,
                            nullptr);
        At<int>(session, 0x28) = 0;
        *peer = '\0';
    }
}

// Outside the unnamed namespace, so the module has the symbol.
NFS_TAKE_ECX_ESI_EDI_CDECL_R(0, void, Challenge_83d1b0,
                             (), ChallengeBody_83d1b0)

}  // namespace nfs::net

NFS_BIND_CODE(0x0083d1b0, nfs::net::Challenge_83d1b0);
NFS_DIAGNOSTIC_CODE(0x0083d1b0, nfs::net::Challenge_83d1b0);
NFS_BIND_CODE(0x0083d990, nfs::net::DropBlock_83d990);
NFS_DIAGNOSTIC_CODE(0x0083d990, nfs::net::DropBlock_83d990);
