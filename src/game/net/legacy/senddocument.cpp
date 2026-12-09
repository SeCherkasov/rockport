#include "core/original_data/shared/text_tokens.h"
#include "game/net/link/outgoing_message_stream.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// Band F: 0x00847260.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The image's own strings, reached through a barrier so that the module does
// not grow copies of its own.
inline const char* Literal(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

constexpr auto kBodyName = NFS_DATA_LOCATION(bodyFieldToken);  // "BODY"
constexpr auto kSubjName = NFS_DATA_LOCATION(rdata_008C6ECC);  // "SUBJ"
constexpr auto kEmpty = NFS_DATA_LOCATION(sharedZeroSentinel);     // ""

// The two identifiers are read as whole words, so they read backwards as text:
// 0x53454E44 lies in memory as "DNES" and 0x42524443 as "CDRB".
constexpr unsigned kSendTag = 0x53454e44u;
constexpr unsigned kBroadcastTag = 0x42524443u;

constexpr unsigned kSendSlot = 2u;
constexpr unsigned kBroadcastSlot = 4u;

constexpr unsigned kLink = 0x000cu;

// 0x0083A670 and 0x0083B210 -- ours: ::nfs::net::ParameterLookup::Find and
// ::nfs::net::ParameterValueReader::Read, so both calls are CodeAt.

// 0x008521B0 -- ours: nfs::net::OutgoingMessageStream::Append.

// 0x00846D50 -- cdecl in its stack half, `ret` bare, plus three registers:
// the run in seconds in eax, the session in esi and the slot in edi. The
// address goes in edx because eax is an argument here. The parameters are
// (seconds, session, slot, first, second) and the asm reads them out of the
// frame, so they are left unnamed. The same thunk is written out in
// src/game/net/rooms/roomrequests.cpp and src/game/net/sessions/sessionrequest.cpp; ours is
// the roomrequests order.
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
// 0x00847260 -- put one composed document on the session's link, filing a
// request for it first when it is one of the two kinds that expect an answer.
//
// cdecl, six stack words, bare `ret`. The document is read at [esp+0x10]
// behind one push, the identifier at [esp+0x10] behind two, the session at
// [esp+0x10] behind three, and the last three at [esp+0x20], [esp+0x24] and
// [esp+0x30] behind four and six.
//
// Two fields of the document are measured before anything else happens, and
// both measurements go through the same pair: 0x0083A670 finds the field and
// 0x0083B210 measures it against a null destination, falling back on the empty
// string at 0x00890978 when the field is not there. The original lays the last
// three words of the measure down first and calls the finder on top of them,
// which is why only two words are taken back after that call.
//
// A BODY over 0xFF and a SUBJ over zero are both refused with -3
// (0x008472B0). The bounds are the original's and they are not the same test:
// BODY is compared signed against 0xFF and SUBJ against zero.
//
// The request slot is 2 for the SEND identifier and 4 for BRDC, and no other
// identifier files one at all. The two words that go with it are the fifth and
// sixth arguments -- the callback and its context -- and the run in seconds is
// the last.
//
// Whatever happened, the document goes out on the link at +0x0C under its own
// identifier with a length of -1, which 0x008521B0 reads as "measure it", and
// the answer is zero.
int SendDocument_847260(void* session, unsigned tag, char* document,
                        void* first, void* second, int seconds) {
    const int body = ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(document, Literal(NFS_LOCATION_ADDRESS(kBodyName))),
        nullptr, 0, Literal(NFS_LOCATION_ADDRESS(kEmpty)));
    if (body > 0xff) {
        return -3;
    }

    const int subject = ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(document, Literal(NFS_LOCATION_ADDRESS(kSubjName))),
        nullptr, 0, Literal(NFS_LOCATION_ADDRESS(kEmpty)));
    if (subject > 0) {
        return -3;
    }

    if (tag == kSendTag) {
        FileRequest_846d50(seconds, session, kSendSlot, first, second);
    } else if (tag == kBroadcastTag) {
        FileRequest_846d50(seconds, session, kBroadcastSlot, first, second);
    }

    OutgoingMessageStream::Append(OutgoingMessageStream::Borrow(At<void*>(session, kLink)), tag, 0,
                                       document, -1);
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00847260, nfs::net::SendDocument_847260);
NFS_DIAGNOSTIC_CODE(0x00847260, nfs::net::SendDocument_847260);
