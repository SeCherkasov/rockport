#include "game/net/link/outgoing_message_stream.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/escaped_parameter.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {

}  // namespace nfs::net



// Band F: 0x00848240.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline const char* Literal(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

constexpr auto kIdName = NFS_DATA_LOCATION(rdata_008C6CE4, 0x10);        // "ID"
constexpr auto kResourceName = NFS_DATA_LOCATION(rdata_008C6E94);  // "RSRC"
constexpr auto kUserName = NFS_DATA_LOCATION(rdata_008B68C4);      // "USER"
constexpr auto kMaxName = NFS_DATA_LOCATION(rdata_008C6F04);       // "MAXR"

constexpr unsigned kLink = 0x000cu;
constexpr unsigned kResource = 0x06b4u;
constexpr unsigned kRoomLimit = 0x09ccu;   // the word just below the block
constexpr unsigned kRoomBlock = 0x09d0u;   // 0x333 bytes cleared on every ask
constexpr unsigned kRoomBlockBytes = 0x333u;

constexpr unsigned kRequestSlot = 3u;
constexpr unsigned kUschTag = 0x55534348u;  // lies in memory as "HCSU"

constexpr int kTextBytes = 0xff;
constexpr unsigned kIdValue = 3u;
constexpr int kMaxValue = 0x14;
constexpr int kRoomLimitValue = 0x270f;

// 0x0083A980 and 0x0083C880 -- ours: nfs::net::ParameterTextEditor::PutInteger and
// nfs::net::PutEscapedParameter.

// 0x008521B0 -- ours: nfs::net::OutgoingMessageStream::Append. A length of -1 means
// "measure it".

// 0x00846D50 -- cdecl in its stack half, `ret` bare, plus three registers: the
// run in seconds in eax, the session in esi and the slot in edi. The address
// goes in edx because eax is an argument here. The parameters are (seconds,
// session, slot, first, second) and the asm reads them out of the frame, so
// they are left unnamed.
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

}  // namespace

// ---------------------------------------------------------------------------
// 0x00848240 -- ask the server for the list of rooms one user is in.
//
// cdecl, five stack words, bare `ret`: the session at [esp+0x110] behind two
// pushes, the user name at [esp+0x110] behind one, and the callback, its
// context and the run in seconds at [esp+0x11C], [esp+0x120] and [esp+0x128]
// behind four. An empty user name is refused with -3 before anything else
// happens (0x0084825F) and everything else answers zero.
//
// The 0x333 bytes from +0x9D0 are cleared first: that is where the answer will
// be collected, and the count just below it at +0x9CC is set to 0x270F, which
// is what the reader treats as "not filled in yet".
//
// The request is filed in slot three and the message built in a local 0x100
// byte line -- ID 3, the session's own resource, the user asked about, and a
// MAXR of 0x14 -- then sent under the USCH identifier with a length of -1,
// which 0x008521B0 reads as "measure it".
//
// The original wraps the whole body in a /GS stack cookie (`mov
// eax,ds:0x906980` into the slot below the frame and `call 0x007D6CB0` before
// each return). We do not reproduce it: the module has no
// __security_check_cookie of its own and the check is not part of what the
// function computes, the same choice as src/game/net/legacy/ecfetchstep.cpp.
int AskUserRooms_848240(void* session, const char* user, void* callback,
                        void* context, int seconds) {
    if (user[0] == '\0') {
        return -3;
    }

    ::nfs::FillBlock(&At<unsigned char>(session, kRoomBlock), 0u,
                     kRoomBlockBytes);

    FileRequest_846d50(seconds, session, kRequestSlot, callback, context);

    char text[0x100];
    text[0] = '\0';
    ::nfs::net::ParameterTextEditor::PutInteger(text, kTextBytes,
                                             Literal(NFS_LOCATION_ADDRESS(kIdName)), kIdValue);
    ::nfs::net::PutEscapedParameter(text, kTextBytes,
                                            Literal(NFS_LOCATION_ADDRESS(kResourceName)),
                                            &At<char>(session, kResource));
    ::nfs::net::PutEscapedParameter(text, kTextBytes,
                                            Literal(NFS_LOCATION_ADDRESS(kUserName)), user);
    ::nfs::net::ParameterTextEditor::PutInteger(text, kTextBytes,
                                             Literal(NFS_LOCATION_ADDRESS(kMaxName)), kMaxValue);

    At<int>(session, kRoomLimit) = kRoomLimitValue;
    OutgoingMessageStream::Append(OutgoingMessageStream::Borrow(At<void*>(session, kLink)), kUschTag, 0,
                                       text, -1);
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00848240, nfs::net::AskUserRooms_848240);
NFS_DIAGNOSTIC_CODE(0x00848240, nfs::net::AskUserRooms_848240);
