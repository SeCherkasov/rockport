#include "core/original_data/shared/ranking_direction_tokens.h"
#include "game/string/byte_string.h"
#include "game/net/link/outgoing_message_stream.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/sessions/session_request_queue.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int Query_8519e0(void* record, unsigned tag);
int Reset_851aa0(void* record);
unsigned PackVersion_83af60(const char* text, unsigned fallback);
void StoreKey_851bf0(void* record, const void* key, int size);
}  // namespace nfs::net
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str



// 0x00841580 -- what the link does with a message while it is being
// redirected: the arm of the connection state machine that runs when the
// state word at +0x08 reads 'rdir'.
//
// Subsystem. `net` on the substance, not on the address band. The object is
// the same link src/game/net/legacy/eesendrequest.cpp and src/game/net/legacy/endpoints.cpp
// work on, offset for offset -- +0x00 the endpoint record 0x008519E0 and
// 0x00851AA0 answer for, +0x04 the owner the timer at 0x00840410 is scheduled
// against (src/game/net/legacy/address.cpp does the same three-line call at
// 0x00840450), +0x08 the four-character state, +0x48 the 0x100-byte text
// field, +0x1838 port, +0x183C address, +0x1844 session number, +0x1848 the
// 0x40-byte mask and +0x188C the local address. It speaks the same
// \name\value message format as the rest of src/game/net: ADDR, PORT, SESS,
// MASK, DIRECT and DOWN are pulled out of the message with the same
// 0x0083A670 / 0x0083B210 pair every file in that directory uses.
//
// Its one caller is 0x008419B0, the message pump of the same link.
//
// Convention. Plain `ret` at 0x00841600 -- the caller cleans up -- and two
// stack words: the length at [esp+0x10C] behind one push (0x00841608) and the
// code at [esp+0x10C] before it (0x00841592). Three more arguments arrive in
// registers and no C++ convention carries them:
//
//   ecx  the status word. Read at 0x008415A1 (`cmp ecx,eax` against -1) and
//        at 0x0084178C (`cmp ecx,0xFEFEFEFE`), written nowhere above either.
//   edx  the link. `mov esi,edx` at 0x0084159D is the body's first use of it
//        and there is no write in front.
//   edi  the message text. Pushed as an argument at 0x00841612, 0x0084164B,
//        0x00841665, 0x0084167D, 0x008416A2, 0x008416C7 and 0x00841705, and
//        the whole 637 bytes contain no instruction that writes it.
//
// The caller loads all three right before the call -- 0x00841BA3 `mov
// edx,[esp+0x14]`, 0x00841BA7 `mov edi,[esp+0x10]`, 0x00841BAB `mov
// ecx,[esp+0x18]`, then `mov edx,esi` at 0x00841BB1 -- so they are arguments
// and not values carried through. That is what the naked thunk below is for;
// it is the NFS_TAKE_ shape of src/core/preserve.h with a register triple the
// header does not carry yet, written out here the way authreply.cpp writes
// its own, and marked so that `make livein` can read from the head what the
// declaration cannot say.
//
// Shape. The code decides everything.
//
//   -1     the exchange ended. A status of -1 with it is the orderly end:
//          the field at +0x48 is copied aside and sent back out as '@tic'
//          ("RC4+MD5-V2") followed by '@dir' carrying the copy. A status of
//          0xFEFEFEFE is the link dropping: a record that still holds a
//          cipher ('cryp') has its key cleared and the state put back to
//          'init', anything else is a reset with the reason 'rdir'. Both of
//          those answer -1; any other status answers 0 having done nothing.
//   '@tic' the message is a key -- it goes into the record whole, length and
//          all, and the answer is 0.
//   '@dir' the redirection itself, below.
//
// Anything else answers 0.
//
// The '@dir' arm reads the local address out of the record into +0x188C, and
// then -- unless the message carries DIRECT, in which case the host it names
// is the one already known -- ADDR through 0x0083AF60 into +0x183C and PORT
// through 0x0083ABC0 into +0x1838. SESS and MASK follow either way, and the
// record is reset. No address at all means the far end said no: DOWN carries
// the reason and the session is torn down with 'down', answering 0. An
// address means the state goes to 'conn', the owner gets the reconnect timer
// and the record is opened on the new address and port; that path answers -1,
// which is what tells 0x008419B0 to stop pumping this message.
//
// The original wraps the body in a /GS stack cookie -- `mov eax,ds:0x906980`
// at 0x00841586 and `call 0x007D6CB0` before each of its six returns. We do
// not reproduce it, the same choice as src/game/net/rooms/roomrequests.cpp and
// src/game/net/accounts/eeloginsteps.cpp: the module carries no
// __security_check_cookie and the check is not part of what the body does.

// The marker the NFS_TAKES_ family of src/core/preserve.h is made of, for a
// register triple that header does not carry. It expands to nothing; `make
// livein` reads the register names straight out of it, so the spelling and
// the order have to be the ones the thunk below actually uses.
#define NFS_TAKES_ECX_EDX_EDI_CDECL

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

char* Offset(void* self, unsigned offset) {
    return reinterpret_cast<char*>(static_cast<unsigned char*>(self) + offset);
}

// An address in .rdata taken through an empty asm so that the compiler carries
// the number rather than folding it into something else.
inline const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

// 0x0083A670 -- cdecl, two stack words. Ours:
// ::nfs::net::ParameterLookup::Find.

// 0x0083B210 -- cdecl, four stack words. Ours:
// ::nfs::net::ParameterValueReader::Read.

// 0x0083ABC0 -- cdecl, two stack words. Ours: nfs::str::ParseInt.
using ParseIntFn = int(const char* text, int fallback);

// 0x0083AF60 -- cdecl, two stack words. Ours:
// nfs::net::PackVersion_83af60, which folds a dotted quad into four bytes
// -- an IPv4 address here, a version number where the name came from.
using PackQuadFn = unsigned(const char* text, unsigned fallback);

// 0x0083A630 -- cdecl, three stack words. Ours: nfs::str::bytes::CopyTerminated.

// 0x008519E0 -- cdecl, two stack words. Ours: nfs::net::Query_8519e0.
using QueryFn = int(void* record, unsigned tag);

// 0x00851AA0 -- cdecl, one stack word. Ours: nfs::net::Reset_851aa0.
using ResetRecordFn = int(void* record);

// 0x00851BF0 -- cdecl, three stack words. Ours: nfs::net::StoreKey_851bf0.
using StoreKeyFn = void(void* record, const void* key, int size);

// 0x00852440 -- cdecl, four stack words. Ours: nfs::net::OpenQuery_852440.
using OpenQueryFn = int(void* record, const char* name, unsigned address,
                        int port);

// 0x008521B0 -- cdecl, five stack words, plain `ret`. Ours:
// nfs::net::OutgoingMessageStream::Append. Put a four-character message with its text
// on the record. The third word is a flag the callers of this body always
// pass as zero and the fifth a length, -1 meaning "measure it".

// 0x008447D0 -- cdecl, four stack words. Ours: nfs::net::Forward_8447d0.
// Arm a callback against the owner. SessionRequestQueue::ScheduleRetry uses
// the same established four-word packet.
using ScheduleFn = void(void* owner, unsigned value, void* callback,
                        void* context);

constexpr unsigned kLinkRecord = 0x00u;
constexpr unsigned kLinkOwner = 0x04u;
constexpr unsigned kLinkState = 0x08u;
constexpr unsigned kLinkField = 0x48u;
constexpr unsigned kLinkPort = 0x1838u;
constexpr unsigned kLinkAddress = 0x183cu;
constexpr unsigned kLinkSession = 0x1844u;
constexpr unsigned kLinkMask = 0x1848u;
constexpr unsigned kLinkLocalAddress = 0x188cu;

constexpr int kFieldBytes = 0x100;
constexpr int kMaskBytes = 0x40;

constexpr unsigned kCodeTicket = 0x40746963u;    // '@tic'
constexpr unsigned kCodeDirect = 0x40646972u;    // '@dir'
constexpr unsigned kStatusDropped = 0xfefefefeu;
constexpr unsigned kTagLocalAddress = 0x6c616472u;  // 'ladr'
constexpr unsigned kTagCipher = 0x63727970u;        // 'cryp'
constexpr unsigned kStateConnecting = 0x636f6e6eu;  // 'conn'
constexpr unsigned kStateInitial = 0x696e6974u;     // 'init'
constexpr unsigned kReasonDown = 0x646f776eu;       // 'down'
constexpr unsigned kReasonRedirect = 0x72646972u;   // 'rdir'

constexpr auto kKeyDirect = NFS_DATA_LOCATION(rdata_008C6954);      // "DIRECT"
constexpr auto kKeyAddress = NFS_DATA_LOCATION(rdata_008C68C0);     // "ADDR"
constexpr auto kKeyPort = NFS_DATA_LOCATION(rdata_008B6D08);        // "PORT"
constexpr auto kKeySession = NFS_DATA_LOCATION(rdata_008B7130);     // "SESS"
constexpr auto kKeyMask = NFS_DATA_LOCATION(rdata_008C68C8);        // "MASK"
constexpr auto kKeyDown = NFS_DATA_LOCATION(downDirectionToken);        // "DOWN"
constexpr auto kCipherName = NFS_DATA_LOCATION(rdata_008C695C);     // "RC4+MD5-V2"
constexpr auto kEmpty = NFS_DATA_LOCATION(sharedZeroSentinel);          // ""

// The end of the exchange with a status of -1: 0x008415A9 through 0x008415E8.
// The field is copied aside before it is sent, because 0x008521B0 is reached
// with the copy and not with the field itself.
int Finish(void* link) {
    void* const record = At<void*>(link, kLinkRecord);

    char copy[kFieldBytes];
    ::nfs::str::bytes::CopyTerminated(copy, kFieldBytes,
                                           Offset(link, kLinkField));

    OutgoingMessageStream::Append(OutgoingMessageStream::Borrow(record), kCodeTicket, 0,
                                            Text(NFS_LOCATION_ADDRESS(kCipherName)), -1);
    OutgoingMessageStream::Append(OutgoingMessageStream::Borrow(record), kCodeDirect, 0, copy,
                                            -1);
    return 0;
}

// The link dropping, 0x0084178C through 0x008417FC. Both ways out answer -1;
// the `push 0x0` at 0x008417AA is shared between the key size of one arm and
// the detail word of the other, which is why the reset below is given null.
int Dropped(void* link) {
    void* const record = At<void*>(link, kLinkRecord);

    if (::nfs::Named<QueryFn>(&::nfs::net::Query_8519e0)(record, kTagCipher) != 0) {
        ::nfs::Named<StoreKeyFn>(&::nfs::net::StoreKey_851bf0)(record, nullptr, 0);
        At<unsigned>(link, kLinkState) = kStateInitial;
        return -1;
    }

    SessionRequestQueue::Reset(static_cast<SessionRequestQueue*>(link), kReasonRedirect, 0);
    return -1;
}

// The redirection, 0x00841639 through 0x0084178B.
int Redirect(void* link, const char* text) {
    void* const record = At<void*>(link, kLinkRecord);

    At<int>(link, kLinkLocalAddress) =
        ::nfs::Named<QueryFn>(&::nfs::net::Query_8519e0)(record, kTagLocalAddress);

    // DIRECT means the message names no new host: the address and port
    // already on the link stay as they are (0x0084165C).
    if (::nfs::net::ParameterLookup::Find(text, Text(NFS_LOCATION_ADDRESS(kKeyDirect))) ==
        nullptr) {
        At<unsigned>(link, kLinkAddress) =
            ::nfs::Named<PackQuadFn>(&::nfs::net::PackVersion_83af60)(
                ::nfs::net::ParameterLookup::Find(text,
                                                        Text(NFS_LOCATION_ADDRESS(kKeyAddress))),
                0u);
        At<int>(link, kLinkPort) = ::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
            ::nfs::net::ParameterLookup::Find(text, Text(NFS_LOCATION_ADDRESS(kKeyPort))), 0);
    }

    At<int>(link, kLinkSession) = ::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_LOCATION_ADDRESS(kKeySession))), 0);

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_LOCATION_ADDRESS(kKeyMask))),
        Offset(link, kLinkMask), kMaskBytes, Text(NFS_LOCATION_ADDRESS(kEmpty)));

    ::nfs::Named<ResetRecordFn>(&::nfs::net::Reset_851aa0)(record);

    const unsigned address = At<unsigned>(link, kLinkAddress);
    if (address == 0u) {
        char reason[kFieldBytes];
        ::nfs::net::ParameterValueReader::Read(
            ::nfs::net::ParameterLookup::Find(text, Text(NFS_LOCATION_ADDRESS(kKeyDown))),
            reason, kFieldBytes, Text(NFS_LOCATION_ADDRESS(kEmpty)));
        SessionRequestQueue::Reset(static_cast<SessionRequestQueue*>(link), kReasonDown,
                                   reinterpret_cast<unsigned>(reason));
        return 0;
    }

    At<unsigned>(link, kLinkState) = kStateConnecting;

    void* const owner = At<void*>(link, kLinkOwner);
    if (owner != nullptr) {
        ::nfs::CodeAt<ScheduleFn>(0x008447d0u)(
            owner, address, reinterpret_cast<void*>(&SessionRequestQueue::OnRetryTimer), link);
    }

    ::nfs::CodeAt<OpenQueryFn>(0x00852440u)(record, nullptr, address,
                                            At<int>(link, kLinkPort));
    return -1;
}

int RedirectStepBody(unsigned status, void* link, const char* text, int length,
                     unsigned code) {
    if (code == 0xffffffffu) {
        if (status == 0xffffffffu) {
            return Finish(link);
        }
        if (status != kStatusDropped) {
            return 0;
        }
        return Dropped(link);
    }

    if (code == kCodeTicket) {
        ::nfs::Named<StoreKeyFn>(&::nfs::net::StoreKey_851bf0)(At<void*>(link, kLinkRecord),
                                               text, length);
        return 0;
    }

    if (code != kCodeDirect) {
        return 0;
    }

    return Redirect(link, text);
}

}  // namespace

// The thunk. The two stack words go down first -- each `push` reads the same
// offset, because it moves both the copy and the argument by one word -- then
// the three registers in the order the body names them, and the whole five
// come off with a `lea` so that the answer in eax survives. The `ret` has no
// operand: cdecl, and the caller's own two words are its own to drop.
NFS_TAKES_ECX_EDX_EDI_CDECL __attribute__((naked)) int
RedirectStep_841580(int, unsigned) {
    __asm__ volatile("push 0x8(%%esp)\n\t"
                     "push 0x8(%%esp)\n\t"
                     "push %%edi\n\t"
                     "push %%edx\n\t"
                     "push %%ecx\n\t"
                     "mov %0, %%eax\n\t"
                     "call *%%eax\n\t"
                     "lea 0x14(%%esp), %%esp\n\t"
                     "ret" ::"i"(&RedirectStepBody));
    __builtin_unreachable();
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00841580, nfs::net::RedirectStep_841580);
NFS_DIAGNOSTIC_CODE(0x00841580, nfs::net::RedirectStep_841580);
