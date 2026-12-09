#include "game/net/link/outgoing_message_stream.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/escaped_parameter.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// 0x00847E30 -- 314 bytes, cdecl, bare `ret`, six stack words, and the answer
// is a plain zero (`xor eax,eax` at 0x00847F5B). One caller: 0x008384B0.
//
// The frame is `sub esp,0x100` and the three saved registers behind it. The
// last word of that 0x100 is the /GS cookie: ds:0x00906980 goes into
// [esp+0x104] at 0x00847E4B and comes back out into ecx at 0x00847F44 for
// 0x007D6CB0. That is the compiler's own guard, not behaviour, and it is not
// written out here -- the same reason an MSVC exception frame is not. What
// the 0x100 is really for is one text buffer, and every `lea` in the body
// resolves to its base: it is emptied by the single byte store at 0x00847E9E
// and appended to six times, each with a limit of 0xFA rather than 0x100.
//
// The arguments, counting from the return address: the session at +0x04
// (esi), the record at +0x08 (edi), two words at +0x0C and +0x10 that go
// straight on to 0x00846D50, a run in seconds at +0x14 and a session number
// at +0x18. That is the shape 0x00848850 takes as well, one selector short.
//
// The request is filed first, under slot 8, and its ticket is the value the
// 'CHID' key at 0x008C6CF4 carries into the line. Then the record's flag word
// at +0xF8 gains 0x20000 -- twice over, once here at 0x00847E8C and once
// again at 0x00847F4E, which is what the original does.
//
// The line itself:
//
//     'RSRC' (0x008C6E94)  session + 0x128
//     0x008C6CF4           the ticket, as a number
//     'USER' (0x008B68C4)  the record itself, read as text
//     'TITL' (0x008C6EB0)  session + 0xD08
//     'SESS' (0x008B7130)  the session number, as a number
//     'GSTR' (0x008C6EFC)  session + 0xF6C
//
// and 0x008521B0 puts it on the session's link at +0xC under 0x47494E56 --
// 'GINV' with the bytes the other way up, the same spelling 'GRSP' and
// 'GRVK' have elsewhere in this corner.

namespace nfs::net {
namespace {

// 0x00846D50 -- cdecl in its stack half, `ret` bare, plus three registers:
// the run in seconds in eax, the session in esi and the slot in edi. Ours:
// nfs::net::FileRequest_846d50. Same thunk as in net/senddocument.cpp.
__attribute__((naked)) int FileRequest_846d50(int, void*, unsigned, void*,
                                              void*) {
    __asm__ volatile("push %%esi\n\t"
                     "push %%edi\n\t"
                     "mov 0xc(%%esp), %%eax\n\t"
                     "mov 0x10(%%esp), %%esi\n\t"
                     "mov 0x14(%%esp), %%edi\n\t"
                     "push 0x1c(%%esp)\n\t"
                     "push 0x1c(%%esp)\n\t"
                     "mov " NFS_ASM_IMM(0) ", %%edx\n\t"
                     "call *%%edx\n\t"
                     "lea 0x8(%%esp), %%esp\n\t"
                     "pop %%edi\n\t"
                     "pop %%esi\n\t"
                     "ret" ::"i"(0x00846d50u));
    __builtin_unreachable();
}

// 0x0083C880 -- cdecl, four stack words. Ours: nfs::net::PutEscapedParameter.
// 0x0083A980 -- cdecl, four stack words. Ours: nfs::net::ParameterTextEditor::PutInteger.
// 0x008521B0 -- cdecl, five stack words. Ours:
// nfs::net::OutgoingMessageStream::Append.

constexpr auto kKeyResource = NFS_DATA_LOCATION(rdata_008C6E94);  // 'RSRC'
constexpr auto kKeyTicket = NFS_DATA_LOCATION(rdata_008C6CE4, 0x10);
constexpr auto kKeyUser = NFS_DATA_LOCATION(rdata_008B68C4);      // 'USER'
constexpr auto kKeyTitle = NFS_DATA_LOCATION(rdata_008C6EB0);     // 'TITL'
constexpr auto kKeySession = NFS_DATA_LOCATION(rdata_008B7130);   // 'SESS'
constexpr auto kKeyString = NFS_DATA_LOCATION(rdata_008C6EFC);    // 'GSTR'

constexpr unsigned kCodeInvite = 0x47494e56u;   // 'GINV', bytes reversed

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline const char* Key(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

int SendGameInvite_847e30(void* session, void* record, void* first,
                          void* second, int seconds, int number) {
    const int ticket = FileRequest_846d50(seconds, session, 8u, first, second);

    At<unsigned>(record, 0xf8) |= 0x20000u;

    char text[0x100];
    text[0] = 0;

    ::nfs::net::PutEscapedParameter(text, 0xfa, Key(NFS_LOCATION_ADDRESS(kKeyResource)),
        reinterpret_cast<const char*>(static_cast<unsigned char*>(session) + 0x128));
    ::nfs::net::ParameterTextEditor::PutInteger(text, 0xfa, Key(NFS_LOCATION_ADDRESS(kKeyTicket)), ticket);
    ::nfs::net::PutEscapedParameter(text, 0xfa, Key(NFS_LOCATION_ADDRESS(kKeyUser)), reinterpret_cast<const char*>(record));
    ::nfs::net::PutEscapedParameter(text, 0xfa, Key(NFS_LOCATION_ADDRESS(kKeyTitle)),
        reinterpret_cast<const char*>(static_cast<unsigned char*>(session) + 0xd08));
    ::nfs::net::ParameterTextEditor::PutInteger(text, 0xfa, Key(NFS_LOCATION_ADDRESS(kKeySession)), number);
    ::nfs::net::PutEscapedParameter(text, 0xfa, Key(NFS_LOCATION_ADDRESS(kKeyString)),
        reinterpret_cast<const char*>(static_cast<unsigned char*>(session) + 0xf6c));

    OutgoingMessageStream::Append(OutgoingMessageStream::Borrow(At<void*>(session, 0xc)), kCodeInvite,
                                         0u, text, -1);

    At<unsigned>(record, 0xf8) |= 0x20000u;
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00847e30, nfs::net::SendGameInvite_847e30);
NFS_DIAGNOSTIC_CODE(0x00847e30, nfs::net::SendGameInvite_847e30);
