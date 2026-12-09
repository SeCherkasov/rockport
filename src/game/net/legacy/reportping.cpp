#include "core/original_data/shared/text_tokens.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/memory/allocation/heap.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {

}  // namespace nfs::net



// Band F: 0x00840220.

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

constexpr auto kNameField = NFS_DATA_LOCATION(nameFieldToken);  // "NAME"
constexpr auto kAddrField = NFS_DATA_LOCATION(rdata_008C68C0);  // "ADDR"
constexpr auto kPingField = NFS_DATA_LOCATION(rdata_008C68B8);  // "PING"

constexpr unsigned kName = 0x0050u;      // the name this probe was made for
constexpr unsigned kOwner = 0x0070u;     // who asked
constexpr unsigned kHandler = 0x0074u;   // where the answer goes
constexpr unsigned kContext = 0x0078u;   // what goes with it
constexpr unsigned kPending = 0x1d24u;   // owner: probes still out

constexpr int kTextBytes = 0x80;
constexpr unsigned kPingWord = 0x70696e67u;  // lies in memory as "gnip"

// 0x0083A980 and 0x0083C880 -- ours: nfs::net::ParameterTextEditor::PutInteger and
// nfs::net::PutEscapedParameter.

// 0x0078AF20 -- ours: nfs::memory::HeapFree, the pool's free.

// The message handed to the owner's handler. Six words, and the original
// writes them one at a time into its own frame at [esp+0x44] through
// [esp+0x58]; the text pointer at +0x10 is the line built just above it.
struct Answer {
    unsigned first;
    unsigned second;
    unsigned kind;
    int failed;
    char* text;
    unsigned last;
};

using HandlerFn = void(void* owner, Answer* answer, void* context);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00840220 -- report one finished ping and let the probe record go.
//
// Not called by name anywhere: 0x00840E56 pushes its address into 0x00844710,
// so it is a callback and its three words are the dispatcher's -- the address
// the probe went to at [esp+0xC0] behind four pushes, the round trip at
// [esp+0xD4] behind six, and the probe record at [esp+0xB0] behind two. cdecl,
// bare `ret`, and no path puts an answer anywhere: both exits fall into the
// cookie check, which is the last thing to touch eax.
//
// A record whose handler slot at +0x74 is empty is dropped on the spot and
// nothing at all happens -- not even the free (`je 0x008402ED` at 0x00840246).
//
// The line is built in a local 0x80 bytes: NAME from the record's own +0x50,
// ADDR from the address, PING from the trip. A trip of zero is what "no
// answer" looks like, and it goes into the message as a failure of minus one
// (`setne dl; dec edx` at 0x008402A8) while the field itself still says zero.
//
// The owner is the record's +0x70 and the count of probes still out lives at
// its +0x1D24; it comes down by one whether the probe answered or not.
void ReportPing_840220(const char* address, int trip, void* record) {
    void* const handler = At<void*>(record, kHandler);
    if (handler == nullptr) {
        return;
    }

    void* const owner = At<void*>(record, kOwner);

    char text[kTextBytes];
    text[0] = '\0';
    ::nfs::net::PutEscapedParameter(text, kTextBytes,
                                            Literal(NFS_LOCATION_ADDRESS(kNameField)),
                                            &At<char>(record, kName));
    ::nfs::net::PutEscapedParameter(text, kTextBytes,
                                            Literal(NFS_LOCATION_ADDRESS(kAddrField)), address);
    ::nfs::net::ParameterTextEditor::PutInteger(text, kTextBytes,
                                             Literal(NFS_LOCATION_ADDRESS(kPingField)), trip);

    Answer answer;
    answer.first = 0u;
    answer.second = 0u;
    answer.kind = kPingWord;
    answer.failed = trip != 0 ? 0 : -1;
    answer.text = text;
    answer.last = 0u;

    reinterpret_cast<HandlerFn*>(handler)(owner, &answer,
                                          At<void*>(record, kContext));

    ::nfs::memory::HeapFree(record);
    At<int>(owner, kPending) -= 1;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00840220, nfs::net::ReportPing_840220);
NFS_DIAGNOSTIC_CODE(0x00840220, nfs::net::ReportPing_840220);
