#include "game/net/rooms/presence_codes.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::net {
namespace {

// 0x008461E0, 105 bytes. Walks the records while the word is non-zero; a
// record whose word is `word` is taken when its code is one of the `count`
// half-words at `codes` (count signed; none when not above 0). The taken
// record's text goes to `into` through 0x0083A630 with `room`, and its code
// is the answer; with none taken the answer is 0.
// cdecl, three stack words, with codes in EBX, count in EDI and the code in AX.
unsigned short LookupCodeBody_8461e0(const unsigned short* codes, int count,
                                     int word, char* into, int room) {
    for (const auto* entry = PresenceCodeTable(); entry->word != 0; ++entry) {
        if (entry->word != word) {
            continue;
        }
        for (int at = 0; at < count; ++at) {
            if (codes[at] == entry->code) {
                ::nfs::str::bytes::CopyTerminated(into, room, entry->text);
                return entry->code;
            }
        }
    }
    return 0;
}

}  // namespace

NFS_TAKE_EBX_EDI_CDECL_R(3, unsigned short, LookupCode_8461e0,
                         ([[maybe_unused]] const unsigned short* codes,
                          [[maybe_unused]] int count,
                          [[maybe_unused]] int word,
                          [[maybe_unused]] char* into,
                          [[maybe_unused]] int room),
                         LookupCodeBody_8461e0)

}  // namespace nfs::net

NFS_BIND_CODE(0x008461e0, nfs::net::LookupCode_8461e0);
NFS_DIAGNOSTIC_CODE(0x008461e0, nfs::net::LookupCode_8461e0);
