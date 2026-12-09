#include "game/net/link/outgoing_message_stream.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/escaped_parameter.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int BuildStatusLine_847320(void* session, void* name, unsigned code, const char* answer, int present, unsigned detail);
}  // namespace nfs::net



// 0x008489A0 -- start one of five kinds of request on a session: clear or set
// a few bits of the session's flag word, record the request in the session's
// own table, and then either build a status line for it (0x00847320) or, for
// the one kind that has no status line, write the request out directly
// (0x008521B0).
//
// cdecl, plain `ret` at 0x00848A96, 0x00848B54 and 0x00848B6E. Seven stack
// arguments:
//
//   +0x04  the session
//   +0x08  the user the request is about; only the fourth kind tests it
//   +0x0C  the kind, 0..4; anything above four answers -3
//   +0x10  and +0x14  passed on to 0x00846D50 on its stack
//   +0x18  a timeout in seconds, passed to 0x00846D50 in eax
//   +0x1C  a session number, written into the line under `SESS`
//
// The `mov eax,ds:0x906980` at 0x008489A6 and the `call 0x007D6CB0` before
// every `ret` are the MSVC stack cookie. They are compiler scaffolding, not
// the function, and are not reproduced.
//
// -- the kinds ---------------------------------------------------------------
//
// The jump table at 0x00848B70 has five entries and they are not in order:
// 0 -> 0x008489EF, 1 -> 0x008489DB, 2 -> 0x00848A15, 3 -> 0x00848B55 (the same
// refusal as out of range), 4 -> 0x00848A01. Each writes the session's word at
// +0xF8 -- kind 0 sets bit 3, the other three clear three different masks --
// and kind 2 is the one that changes the code word from 'PRSG' (0x47525350) to
// 'KVRG' (0x4752564B) and is the only one that guards its user argument
// against null before touching +0xF8.
//
// The text at [kind * 4 + 0x0090D38C] is read by the original *before* the
// range check (0x008489BC), which for a kind out of range is a read past the
// table. It is read here on the path that uses it instead; the value is not
// used on the refusing path and the read has no other effect.
//
// -- the register call -------------------------------------------------------
//
// 0x00846D50 takes three of its arguments in registers -- the seconds in eax,
// the slot 7 in edi, the session in esi -- and two on the stack. That is the
// whole-program optimiser's own convention and no C++ signature can say it, so
// the call goes through a naked thunk written out here. `make livein` does not
// read a hand-written thunk, so what the thunk does is stated in this comment:
// it lays eax, edi and esi down and pushes the two stack words, and it saves
// and restores esi and edi because they belong to our caller.
//
// The answer of 0x00846D50 is the session's own counter after the increment,
// and it goes on as the `detail` of the status line.

namespace nfs::net {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00846D50 -- cdecl in its stack half, `ret` bare, plus eax, edi and esi.
// The address goes in ecx: eax is an argument here.
// The parameters are (first, second, seconds, slot, session) and are read out
// of the frame by the asm, so they are left unnamed.
__attribute__((naked)) int RecordRequest_846d50(void*, void*, int, int, void*) {
    __asm__ volatile("push %%esi\n\t"
                     "push %%edi\n\t"
                     "mov 0x14(%%esp), %%eax\n\t"
                     "mov 0x18(%%esp), %%edi\n\t"
                     "mov 0x1c(%%esp), %%esi\n\t"
                     "push 0x10(%%esp)\n\t"
                     "push 0x10(%%esp)\n\t"
                     "mov " NFS_ASM_IMM(0) ", %%ecx\n\t"
                     "call *%%ecx\n\t"
                     "add $0x8, %%esp\n\t"
                     "pop %%edi\n\t"
                     "pop %%esi\n\t"
                     "ret" ::"i"(0x00846d50u));
    __builtin_unreachable();
}

// 0x00847320 -- cdecl, six stack words. Ours, in net/sessionquery.cpp.
using StatusLineFn = int(void* session, void* name, unsigned code,
                         const char* answer, int present, unsigned detail);
// 0x008521B0 -- cdecl, five stack words, plain `ret`. Ours:
// nfs::net::OutgoingMessageStream::Append.
// The two key/value writers, both ours.

constexpr unsigned kCodeRequest = 0x47525350u;  // 'PRSG'
constexpr unsigned kCodeRevoke = 0x4752564bu;   // 'KVRG'

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

int PublishSessionRequest_8489a0(void* session, void* user, unsigned kind,
                                 void* first, void* second, int seconds,
                                 int number) {
    if (kind > 4u) {
        return -3;
    }

    const char* const answer =
        *reinterpret_cast<const char* const*>(NFS_AT(data_0090D38C) + kind * 4u);

    unsigned code = kCodeRequest;
    switch (kind) {
        case 0u:
            At<unsigned>(user, 0xf8) |= 0x8u;
            break;
        case 1u:
            At<unsigned>(user, 0xf8) &= 0xfbbf73f7u;
            break;
        case 2u:
            code = kCodeRevoke;
            if (user != nullptr) {
                At<unsigned>(user, 0xf8) &= 0xfbfd73f7u;
            }
            break;
        case 3u:
            return -3;
        default:
            At<unsigned>(user, 0xf8) &= 0xfbbd73f7u;
            break;
    }

    const int detail = RecordRequest_846d50(first, second, seconds, 7, session);

    if (code != kCodeRevoke) {
        return ::nfs::Named<StatusLineFn>(&::nfs::net::BuildStatusLine_847320)(
            session, user, code, answer, 0, static_cast<unsigned>(detail));
    }

    char text[0x100];
    text[0] = 0;

    if (user != nullptr) {
        ::nfs::net::PutEscapedParameter(text, 0xfa,
                                                Text(NFS_AT(rdata_008B68C4)), reinterpret_cast<const char*>(user));
    }

    ::nfs::net::PutEscapedParameter(
        text, 0xfa, Text(NFS_AT(rdata_008C6E94)),
        reinterpret_cast<const char*>(static_cast<unsigned char*>(session) + 0x128));
    ::nfs::net::ParameterTextEditor::PutInteger(text, 0xfa, Text(NFS_AT(rdata_008C6CE4, 0x10)),
                                             detail);
    ::nfs::net::PutEscapedParameter(
        text, 0xfa, Text(NFS_AT(rdata_008C6EB0)),
        reinterpret_cast<const char*>(static_cast<unsigned char*>(session) + 0xd08));
    ::nfs::net::ParameterTextEditor::PutInteger(text, 0xfa, Text(NFS_AT(rdata_008B7130)),
                                             number);

    OutgoingMessageStream::Append(OutgoingMessageStream::Borrow(At<void*>(session, 0x0c)), kCodeRevoke,
                                        0, text, -1);
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008489a0, nfs::net::PublishSessionRequest_8489a0);
NFS_DIAGNOSTIC_CODE(0x008489a0, nfs::net::PublishSessionRequest_8489a0);
