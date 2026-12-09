#include "core/original_data/shared/text_tokens.h"
#include "game/net/rooms/lobby_session.h"
#include "game/net/platform/network_clock.h"
#include "game/net/parameters/escaped_parameter.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Band F: 0x00848640.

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

constexpr auto kResourceName = NFS_DATA_LOCATION(rdata_008C6E94);  // "RSRC"
constexpr auto kShowName = NFS_DATA_LOCATION(showFieldToken);      // "SHOW"

// Seven words of text, one per state, at 0x0090D370.
constexpr auto kShowTable = NFS_DATA_LOCATION(data_0090D370);
constexpr int kShowCount = 7;

constexpr unsigned kLink = 0x000cu;
constexpr unsigned kLine = 0x0454u;      // the line the presence is built in
constexpr unsigned kDue = 0x04e0u;       // when the line is next to go out
constexpr unsigned kState = 0x04e4u;     // the state that line stands for
constexpr unsigned kCallback = 0x08dcu;
constexpr unsigned kContext = 0x08d8u;

constexpr int kLineBytes = 0x80;

// 0x0083C880 -- ours: nfs::net::PutEscapedParameter.

// 0x00847940 -- ours: nfs::net::LobbySession::RequestRosterLists.

// 0x00846A70 -- ours: nfs::net::PublishStatusLine_846a70. It takes the session
// in edi and nothing on the stack, so the reach is a thunk of its own; the
// same one is written out at the definition.
__attribute__((naked)) void PublishStatusLine_846a70(void* /*session*/) {
    __asm__ volatile("push %%edi\n\t"
                     "mov 0x8(%%esp), %%edi\n\t"
                     "mov " NFS_ASM_IMM(0) ", %%eax\n\t"
                     "call *%%eax\n\t"
                     "pop %%edi\n\t"
                     "ret" ::"i"(0x00846a70u));
    __builtin_unreachable();
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00848640 -- put the session into one of the seven presence states and
// rebuild the line that says so.
//
// cdecl, five stack words, bare `ret`, and zero is the answer on every path.
// The session is read at [esp+0x14] behind four pushes, the resource at
// [esp+0x18], the state at [esp+0x20] behind five, and the last two at
// [esp+0x20] and [esp+0x24] behind four. The original spends its own first
// argument slot on the tick reading (0x0084865A) and takes it back out at
// 0x008486A9, which is why the same [esp+0x34] is a time and not the session.
//
// The word the SHOW field carries comes out of the seven-word table at
// 0x0090D370, indexed by the state; a state below zero or from seven up takes
// the first word instead (0x0084866E) rather than being refused.
//
// The line at +0x454 is emptied by hand before the first field goes in
// (0x0084868A) -- the field writer appends, so without that the line would
// carry what the last state put there.
//
// +0x4E0 is when the line is next due out and +0x4E4 the state it stands for.
// An unset due time is set one delay ahead of now; a state that really changed
// sets it to now, so the line goes out on this very call. The publisher at
// 0x00846A70 clears it again.
//
// One state change does more than that: leaving state five or six for state
// one with the fifth argument clear asks the server for the room lists again
// (0x008486F1), with the callback and context the session already holds.
int SetPresence_848640(void* session, const char* resource, int state,
                       unsigned delay, int quiet) {
    const unsigned now = ::nfs::net::ReadEndpointClock(
        At<unsigned>(session, kLink));

    const char* show;
    if (state >= 0 && state < kShowCount) {
        show = reinterpret_cast<const char*>(
            *reinterpret_cast<unsigned*>(NFS_LOCATION_ADDRESS(kShowTable) +
                                         static_cast<unsigned>(state) * 4u));
    } else {
        show = reinterpret_cast<const char*>(
            *reinterpret_cast<unsigned*>(NFS_LOCATION_ADDRESS(kShowTable)));
    }

    char* const line = &At<char>(session, kLine);
    line[0] = '\0';
    ::nfs::net::PutEscapedParameter(line, kLineBytes,
                                            Literal(NFS_LOCATION_ADDRESS(kResourceName)), resource);
    ::nfs::net::PutEscapedParameter(line, kLineBytes,
                                            Literal(NFS_LOCATION_ADDRESS(kShowName)), show);

    if (At<unsigned>(session, kDue) == 0) {
        At<unsigned>(session, kDue) = now + delay;
    }

    const int standing = At<int>(session, kState);
    if (standing != state) {
        if ((standing == 5 || standing == 6) && state == 1 && quiet == 0) {
            LobbySession::RequestRosterLists(
                LobbySession::Borrow(session), At<void*>(session, kCallback),
                At<void*>(session, kContext));
        }
        At<int>(session, kState) = state;
        At<unsigned>(session, kDue) = now;
    }

    if (now >= At<unsigned>(session, kDue)) {
        PublishStatusLine_846a70(session);
    }
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00848640, nfs::net::SetPresence_848640);
NFS_DIAGNOSTIC_CODE(0x00848640, nfs::net::SetPresence_848640);
