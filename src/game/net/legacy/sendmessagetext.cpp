#include "game/net/sessions/session_request_queue.h"
#include "game/net/parameters/binary_parameter.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/escaped_parameter.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
int OnEvent_83cfb0(unsigned, void* event, void* stream);
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// 0x0083D010 -- build the 'mesg' text and send it.
//
// Thirteen callers, and the arguments do not all come on the stack: the object
// arrives in esi and the optional PARM value in edi, neither of them written
// before they are read. MSVC 7.1 handed them out that way and no C++
// declaration says it, so the body is reached through the esi/edi thunk from
// src/core/preserve.h -- see the note on callee-saved registers as arguments
// in docs/RULES.md. Two words do come on the stack: the PRIV value first and the
// MESG value second.
//
// Two texts are built, not one. The inner one is 0x280 bytes and carries TYPE
// (the four-byte tag the object holds at +0x04, written as a number) and MESG;
// PARM joins it when edi is not null. The outer one is 0x300 bytes and carries
// ATTR, PRIV, and then the whole inner text as its TEXT field. That nesting is
// why the sizes differ and why the inner buffer has to outlive the last write
// into the outer one.
//
// The tag pushed at 0x0083D0E9 is 0x6D657367, which as an MSVC multi-character
// literal is 'mesg'; the same band writes 'rept' and 'dper' the same way.
//
// The frame carries a security cookie -- 0x00906980 in, 0x007D6CB0 out -- and
// that is bookkeeping for a buffer this module does not build the same way.
// It is not reproduced.
//
// None of the thirteen callers reads the answer: 0x0083D110 returns without
// touching eax, 0x0083D820 zeroes it, and 0x0083D3D0 falls straight into its
// own epilogue. The body is void.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// 0x0083A980 -- cdecl, four arguments; puts a number under a key.
// 0x0083C880 -- cdecl, four arguments; puts a string under a key.
using PutStringFn = int(char* text, int size, const char* key,
                         const char* value);
// 0x0083ACD0 -- cdecl, four arguments; puts a flag word under a key.

}  // namespace

void SendMessageTextBody(void* self, const char* parm, const char* privilege,
                         const char* message) {
    char inner[0x280];
    inner[0] = '\0';
    ::nfs::net::ParameterTextEditor::PutInteger(inner, 0x280, Text(NFS_AT(rdata_008B6F04)),
                                             At<int>(self, 0x04));
    ::nfs::net::PutEscapedParameter(inner, 0x280, Text(NFS_AT(rdata_008C67FC)),
                                            message);
    if (parm != nullptr) {
        ::nfs::net::PutEscapedParameter(inner, 0x280,
                                                Text(NFS_AT(rdata_008B6CE0)), parm);
    }

    char outer[0x300];
    outer[0] = '\0';
    ::nfs::net::BinaryParameter::WriteFlagLetters(outer, 0x300, Text(NFS_AT(rdata_008B6E64)),
                                           __builtin_bit_cast(int, 0x01004020u));
    ::nfs::net::PutEscapedParameter(outer, 0x300, Text(NFS_AT(rdata_0089E98C)),
                                            privilege);
    ::nfs::net::PutEscapedParameter(outer, 0x300, Text(NFS_AT(rdata_008B6E6C)),
                                            inner);

    SessionRequestQueue::SendRequest(
        reinterpret_cast<SessionRequestQueue*>(At<unsigned>(self, 0x00)),
        0x6d657367u, outer,
        SessionRequestQueue::ReplyWith(&OnEvent_83cfb0), self);
}

NFS_TAKE_ESI_EDI_CDECL(2, SendMessageText_83d010,
                       (const char* /* privilege */, const char* /* message */),
                       SendMessageTextBody)

}  // namespace nfs::net

NFS_BIND_CODE(0x0083d010, nfs::net::SendMessageText_83d010);
NFS_DIAGNOSTIC_CODE(0x0083d010, nfs::net::SendMessageText_83d010);
