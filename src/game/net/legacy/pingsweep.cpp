#include "game/time/clock.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/escaped_parameter.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {

}  // namespace nfs::net
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str
namespace nfs::sweep49 {
unsigned Take_856430(void* self, void* body, int* length, void* record);
}  // namespace nfs::sweep49
namespace nfs::time {
unsigned TickCount();
}  // namespace nfs::time



// 0x00844410 -- one turn of the latency sweep the lobby keeps over its peers.
//
// The object holds the peers as 0x4C-byte entries from +0x20 on, counted at
// +0x4: the peer's address as text in the first 0x40 bytes, a word at +0x40, a
// pair of second stamps at +0x42 and +0x43, and a callback with its context at
// +0x44 and +0x48. The word is a round trip in milliseconds in its low twelve
// bits and a state in its top: 0x8000 asks for a probe, 0x4000 waits for the
// answer, 0x2000 gave up. Behind the entries the object keeps the channel at
// +0x1C, a global callback with its context at +0x14 and +0x18, a second
// counter at +0x8 with the tick it last stepped at +0xC, and the tick of the
// last probe at +0x10.
//
// The second counter steps by whole seconds of tick, and the tick it counts
// from moves by exactly those seconds, so the remainder is carried. Hundredths
// of a second since the last probe is the budget for this turn: no more probes
// go out than that.
//
// Per entry, in this order:
//
//   * an entry whose +0x42 has caught up with the second counter is either
//     dropped -- when its +0x43 is a whole minute behind, and dropping it
//     means the last entry is copied over it and the count goes down -- or
//     put back into 0x8000 with both stamps a second in the past;
//   * an entry asking for a probe, while the budget lasts, gets "ID" and
//     "ADDR" written into a 0x80-byte text buffer and sent over the channel;
//     its word keeps the last round trip and takes 0x4000, both stamps go a
//     second back, and the object's last-probe tick is brought up to now;
//   * an entry waiting for an answer exactly five seconds (the counter less
//     its +0x42, less one) is given up on: the word becomes 0x2000 and the
//     entry's own callback is called with a zero round trip and then cleared.
//
// What is left of the turn is the messages the channel has queued. A message
// whose kind at +0x50 is 1 goes to the global callback with the value at +0x44
// and nothing else happens. Any other message is matched to an entry: first by
// the "ID" it carries, which is the entry's index and is only believed when
// the address at the message's head also matches, then by a walk over every
// entry looking for that address. The match keeps the value at +0x44, clamped
// to 0xFFF, as its whole word -- state bits included, so the entry falls out
// of the sweep -- and calls the entry's callback with it once.
//
// cdecl, bare `ret`, one stack argument. The security cookie is MSVC 7.1's /GS
// check and is not reproduced.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0084BCB0 -- ours, nfs::time::TickCount.

// 0x0083A980 and 0x0083C880 -- ours, nfs::net::ParameterTextEditor::PutInteger and
// nfs::net::PutEscapedParameter. cdecl, four stack words each.

// 0x008563D0 -- send the text to the address over the channel. Not ours, so
// the call goes to the game's own code. cdecl, four stack words.
using SendFn = void(void* channel, const char* address, const char* body,
                    int flags);

// 0x00856430 -- ours, nfs::sweep49::Take_856430: the head of the channel's
// queue, with the message descriptor filled in.
using TakeFn = unsigned(void* channel, void* body, int* length, void* record);

// 0x0083A670 and 0x0083ABC0 -- ours, ::nfs::net::ParameterLookup::Find and
// nfs::str::ParseInt.
using ParseFn = int(const char* text, int base);

// The entries' own callback and the object's global one take the same three
// words: the address text, a round trip and the context.
using NoticeFn = void(const void* address, int value, void* context);

constexpr auto kIdName = NFS_DATA_LOCATION(rdata_008C6CE4, 0x10);    // 'ID'
constexpr auto kAddrName = NFS_DATA_LOCATION(rdata_008C68C0);  // 'ADDR'

constexpr unsigned kStride = 0x4cu;
constexpr unsigned kEntries = 0x20u;

// The 0x40 bytes of address text, compared the way the original compares them:
// `repz cmpsd` over sixteen words.
inline bool SameWords(const void* left, const void* right, unsigned count) {
    const void* source = left;
    const void* destination = right;
    unsigned words = count;
    unsigned char equal;
    __asm__ volatile(
        "repz cmpsl\n\t"
        "sete %3"
        : "+S"(source), "+D"(destination), "+c"(words), "=q"(equal)
        :
        : "memory", "cc");
    return equal != 0;
}

}  // namespace

void SweepPeerLatency_844410(void* self) {
    const unsigned now = ::nfs::time::TickCount();

    // 0x0084443B: the divide by 1000 MSVC wrote as a multiply.
    const unsigned seconds = (now - At<unsigned>(self, 0xc)) / 1000u;
    if (seconds != 0) {
        At<unsigned char>(self, 0x8) =
            static_cast<unsigned char>(At<unsigned char>(self, 0x8) + seconds);
        At<unsigned>(self, 0xc) += seconds * 1000u;
    }

    // 0x00844467: and the divide by 100.
    const unsigned budget = (now - At<unsigned>(self, 0x10)) / 100u;

    char text[0x80];
    unsigned sent = 0;

    unsigned char* const entries =
        &At<unsigned char>(self, kEntries);

    if (At<unsigned>(self, 0x4) != 0) {
        unsigned index = 0;
        unsigned char* entry = entries;
        for (;;) {
            if (entry[0x42] == At<unsigned char>(self, 0x8)) {
                const unsigned age =
                    (At<unsigned char>(self, 0x8) - entry[0x43]) & 0xffu;
                if (age >= 0x3c) {
                    // 0x008444AD: the last entry takes this one's place.
                    const unsigned char* const last =
                        entries + (At<unsigned>(self, 0x4) - 1) * kStride;
                    ::nfs::CopyWords(entry, last, 0x13);
                    At<unsigned>(self, 0x4) -= 1;
                } else {
                    At<unsigned short>(entry, 0x40) = 0x8000;
                    const unsigned char back =
                        static_cast<unsigned char>(At<unsigned char>(self, 0x8) - 1);
                    entry[0x43] = back;
                    entry[0x42] = back;
                }
            }

            if ((entry[0x41] & 0x80) != 0 && sent < budget) {
                text[0] = '\0';
                ::nfs::net::ParameterTextEditor::PutInteger(
                    text, 0x80, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kIdName)),
                    static_cast<int>(index));
                ::nfs::net::PutEscapedParameter(
                    text, 0x80, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kAddrName)),
                    reinterpret_cast<const char*>(entry));
                ::nfs::CodeAt<SendFn>(0x008563d0u)(
                    At<void*>(self, 0x1c),
                    reinterpret_cast<const char*>(entry), text, -1);

                At<unsigned short>(entry, 0x40) = static_cast<unsigned short>(
                    (At<unsigned short>(entry, 0x40) & 0xfffu) | 0x4000u);
                const unsigned char back =
                    static_cast<unsigned char>(At<unsigned char>(self, 0x8) - 1);
                entry[0x43] = back;
                entry[0x42] = back;
                ++sent;
                At<unsigned>(self, 0x10) = now;
            }

            if ((entry[0x41] & 0x40) != 0) {
                const unsigned char waited = static_cast<unsigned char>(
                    At<unsigned char>(self, 0x8) - entry[0x42] - 1);
                if (waited == 4) {
                    NoticeFn* const notice = At<NoticeFn*>(entry, 0x44);
                    At<unsigned short>(entry, 0x40) = 0x2000;
                    if (notice != nullptr) {
                        notice(entry, 0, At<void*>(entry, 0x48));
                        At<NoticeFn*>(entry, 0x44) = nullptr;
                    }
                }
            }

            ++index;
            entry += kStride;
            if (index >= At<unsigned>(self, 0x4)) {
                break;
            }
        }
    }

    // 0x008445C6: the descriptor is the 0x58 bytes 0x00856430 clears.
    alignas(4) unsigned char record[0x58];
    int length = 0x80;

    // The length is set once. The second and every later take is made with
    // whatever the one before it left there, which is the original's own doing.
    while (::nfs::Named<TakeFn>(&::nfs::sweep49::Take_856430)(At<void*>(self, 0x1c), text,
                                              &length, record) != 0) {
        if (At<int>(record, 0x50) == 1 && At<void*>(self, 0x14) != nullptr) {
            At<NoticeFn*>(self, 0x14)(record, At<int>(record, 0x44),
                                      At<void*>(self, 0x18));
            continue;
        }

        unsigned char* found = nullptr;

        const int named = ::nfs::Named<ParseFn>(&::nfs::str::ParseInt)(
            ::nfs::net::ParameterLookup::Find(
                text, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kIdName))),
            0);
        if (named >= 0 && named < At<int>(self, 0x4)) {
            unsigned char* const candidate =
                entries + static_cast<unsigned>(named) * kStride;
            if (SameWords(candidate, record, 0x10)) {
                found = candidate;
            }
        }

        if (found == nullptr && At<unsigned>(self, 0x4) != 0) {
            unsigned index = 0;
            unsigned char* candidate = entries;
            for (;;) {
                if (SameWords(candidate, record, 0x10)) {
                    found = entries + index * kStride;
                    break;
                }
                ++index;
                candidate += kStride;
                if (index >= At<unsigned>(self, 0x4)) {
                    break;
                }
            }
        }

        if (found == nullptr) {
            continue;
        }

        // 0x00844695: the round trip is clamped, in the descriptor as well.
        if (At<int>(record, 0x44) > 0xfff) {
            At<int>(record, 0x44) = 0xfff;
        }
        At<unsigned short>(found, 0x40) =
            static_cast<unsigned short>(At<int>(record, 0x44));

        NoticeFn* const notice = At<NoticeFn*>(found, 0x44);
        if (notice != nullptr) {
            notice(record, At<int>(record, 0x44), At<void*>(found, 0x48));
            At<NoticeFn*>(found, 0x44) = nullptr;
        }
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00844410, nfs::net::SweepPeerLatency_844410);
NFS_DIAGNOSTIC_CODE(0x00844410, nfs::net::SweepPeerLatency_844410);
