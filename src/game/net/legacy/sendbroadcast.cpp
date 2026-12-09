#include "core/original_data/shared/text_tokens.h"
#include "game/net/link/outgoing_message_stream.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// The 'BRDC' request of the messaging session: a broadcast message filed
// under request slot 4 and put on the session's link. Belongs next to
// net/gameinvite.cpp and net/senddocument.cpp, the same shape of request.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline const char* Text848750(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// 0x0083A670 -- the value of a named field of a message, cdecl, two words.
// 0x0083B210 -- that value copied out (here only measured: no buffer, no
// room), cdecl, four words; its length in eax.
// 0x008521B0 -- put a message on a link, cdecl, five words.

// 0x00846D50 -- file a request (net/requestrecord.cpp): the run in seconds
// in eax, the session in esi, the slot in edi, two cdecl words, bare `ret`;
// its answer (the ticket) is not read here.
NFS_PASS_EAX_ESI_EDI_CDECL_R(2, int, FileRequest_848750Call,
                             ([[maybe_unused]] void* first,
                              [[maybe_unused]] void* second,
                              [[maybe_unused]] int seconds,
                              [[maybe_unused]] void* session,
                              [[maybe_unused]] int slot),
                             0x00846d50u)

constexpr auto kBody848750 = NFS_DATA_LOCATION(bodyFieldToken);     // "BODY"
constexpr auto kSubject848750 = NFS_DATA_LOCATION(rdata_008C6ECC);  // "SUBJ"
constexpr auto kEmpty848750 = NFS_DATA_LOCATION(sharedZeroSentinel);    // ""
constexpr unsigned kBroadcast848750 = 0x42524443u;  // 'BRDC'

}  // namespace

// 0x00848750, 145 bytes. Sends a broadcast. cdecl, five words (the
// session, the message text, two words handed on to 0x00846D50 and the run
// in seconds), bare `ret`; the answer -3 or 0 in eax. The one caller is
// 0x008386B0.
//
// 0x00848751..0x0084879E: a BODY longer than 0xFF (signed) or any SUBJ at
//   all answers -3.
// 0x008487A7..0x008487DD: the request goes to slot 4, then the text to the
//   session's link (+0xC) as 'BRDC' with the length -1; the answer is 0.
int Broadcast_848750(void* session, const char* message, void* first,
                     void* second, int seconds) {
    const int body = ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(message,
                                               Text848750(NFS_LOCATION_ADDRESS(kBody848750))),
        nullptr, 0, Text848750(NFS_LOCATION_ADDRESS(kEmpty848750)));
    if (body > 0xff) {
        return -3;
    }
    const int subject = ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(message,
                                               Text848750(NFS_LOCATION_ADDRESS(kSubject848750))),
        nullptr, 0, Text848750(NFS_LOCATION_ADDRESS(kEmpty848750)));
    if (subject > 0) {
        return -3;
    }
    FileRequest_848750Call(first, second, seconds, session, 4);
    OutgoingMessageStream::Append(OutgoingMessageStream::Borrow(At<void*>(session, 0xc)),
                                        kBroadcast848750, 0u, message, -1);
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00848750, nfs::net::Broadcast_848750);
NFS_DIAGNOSTIC_CODE(0x00848750, nfs::net::Broadcast_848750);
