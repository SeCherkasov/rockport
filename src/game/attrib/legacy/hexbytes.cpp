#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// 0x004529D0 -- a run of hexadecimal digit pairs into the bytes they spell.
//
// The arguments arrive in registers and not on the stack: the text in eax and
// the destination in ecx (0x004529D2 and 0x004529D4, before anything is
// pushed). That is regparm(3) with the middle argument unused, the same shape
// core/hash.h already carries for HashBufferSeeded -- edx is the slot GCC
// would fill second, and naming it is the only way to put the third argument
// in ecx.
//
// The digit test is SIGNED (`jl`/`jg` on al, at 0x004529FA and the five pairs
// below it), so every byte from 0x80 up falls past all three ranges and
// contributes zero -- and so does any other character. There is no error and
// no early stop: a string of rubbish decodes to a run of zeroes.
//
// Only whole pairs are decoded; the length is halved with `shr eax,1` at
// 0x004529E9, so a trailing odd digit is dropped and an empty string writes
// nothing at all.

namespace nfs::attrib {
namespace {

// '0'-'9', 'a'-'f' and 'A'-'F' in the order the original tries them; anything
// else, including every byte with the high bit set, is zero.
unsigned char HexDigit(char digit) {
    if (digit >= '0' && digit <= '9') {
        return static_cast<unsigned char>(digit - '0');
    }
    if (digit >= 'a' && digit <= 'f') {
        return static_cast<unsigned char>(digit - 0x57);
    }
    if (digit >= 'A' && digit <= 'F') {
        return static_cast<unsigned char>(digit - 0x37);
    }
    return 0;
}

}  // namespace

void NFS_REGPARM3 HexToBytes_4529d0(const char* text, unsigned unused_edx,
                                    unsigned char* out) {
    (void)unused_edx;

    const unsigned length = ::nfs::TextLength(text);

    unsigned pairs = length >> 1;
    if (pairs == 0) {
        return;
    }

    const char* read = text;
    do {
        const char high = read[0];
        const char low = read[1];
        read += 2;
        // Both halves are folded into one byte with 8-bit operations
        // (`shl al,0x4; or al,cl`), so nothing above the low byte survives.
        *out++ = static_cast<unsigned char>(
            (static_cast<unsigned char>(HexDigit(high) << 4)) | HexDigit(low));
        --pairs;
    } while (pairs != 0);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x004529d0, nfs::attrib::HexToBytes_4529d0);
NFS_DIAGNOSTIC_CODE(0x004529d0, nfs::attrib::HexToBytes_4529d0);
