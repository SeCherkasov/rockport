#include "game/net/platform/network_clock.h"
#include "game/string/formatting/formatter.h"
#include "game/net/parameters/binary_parameter.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"



// 0x00846300 -- fold the object's four tag bytes into the sixteen-bit number
// the caller files at +0x1AC.
//
// cdecl, one stack word, plain `ret`; the argument sits at [esp+0x30] behind
// the 0x2C-byte frame. The answer is written as `mov ax,WORD PTR [esp+0x24]`
// at 0x0084637A -- sixteen bits, and the one caller reads it that way too
// (`movzx edx,ax` at 0x008492AF), so the type here is `unsigned short` and
// both arms of the body answer through it.
//
// The frame carries two buffers. The lower one, seventeen bytes at [esp+0x00],
// is cleared by four word stores and one byte store (0x0084630E..0x0084631D)
// and is what the answer is finally read out of. The upper one, [esp+0x14], is
// where the text is built. The word at [esp+0x28] is the /GS cookie, which
// this module does not reproduce.
//
// The refusal is three tests that all land on the same arm at 0x0084638F: the
// name at +0xA8 must be there and not empty, and the fourth tag byte at +0xB7
// must not be zero. `lea ecx,[eax+0xa8]; test ecx,ecx` is an inlined
// accessor's null check on a fixed base plus a constant, so it never fires; it
// is kept as the original wrote it.
//
// On refusal the object's word at +0x0C is handed to 0x00852430 and its answer
// -- the tick count -- is what comes back, narrowed to sixteen bits by the
// caller.
//
// Otherwise the four bytes at +0xB4..+0xB7 are widened with `movsx`, so they
// are signed, and printed through the `$%c%c%c%c` at 0x008C6E88 in that order
// (the pushes at 0x00846348..0x00846359 run backwards). 0x0083B4D0 then reads
// that text back as an escape sequence into the seventeen-byte buffer, and its
// first two bytes are the answer.

namespace nfs::net {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// 0x007C6100 -- sprintf. cdecl, variadic, bare `ret`. Ours:
// nfs::::nfs::str::format::PrintfFormatter::PrintBuffer.
constexpr auto kFormat = NFS_DATA_LOCATION(rdata_008C6E88);
constexpr unsigned kNameAt = 0xa8u;
constexpr unsigned kTagAt = 0xb4u;

}  // namespace

unsigned short FoldTagToWord_846300(void* self) {
    // The seventeen bytes are cleared a word at a time, as the original does,
    // and through StoreWord because the answer below is read back out of them
    // as a different type.
    unsigned char decoded[0x11];
    ::nfs::StoreWord(decoded, 0x00, 0u);
    ::nfs::StoreWord(decoded, 0x04, 0u);
    ::nfs::StoreWord(decoded, 0x08, 0u);
    ::nfs::StoreWord(decoded, 0x0c, 0u);
    decoded[0x10] = 0;

    const char* const name =
        reinterpret_cast<const char*>(static_cast<unsigned char*>(self) +
                                      kNameAt);
    const signed char last = At<signed char>(self, kTagAt + 3u);

    if (name != nullptr && *name != '\0' && last != 0) {
        char text[0x14];
        ::nfs::str::format::PrintfFormatter::PrintBuffer(
            text, Text(NFS_LOCATION_ADDRESS(kFormat)), At<signed char>(self, kTagAt + 0u),
            At<signed char>(self, kTagAt + 1u),
            At<signed char>(self, kTagAt + 2u), last);

        ::nfs::net::BinaryParameter::Read(text, decoded,
                                               static_cast<int>(sizeof decoded));

        unsigned short answer;
        __builtin_memcpy(&answer, decoded, sizeof answer);
        return answer;
    }

    return static_cast<unsigned short>(
        ::nfs::net::ReadEndpointClock(
            At<unsigned>(self, 0x0c)));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00846300, nfs::net::FoldTagToWord_846300);
NFS_DIAGNOSTIC_CODE(0x00846300, nfs::net::FoldTagToWord_846300);
