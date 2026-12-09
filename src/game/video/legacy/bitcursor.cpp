#include "core/hook.h"
#include "core/original.h"

// The bit cursor the coefficient decoder of video/huffcoeffs.cpp reads
// through: {bits left in the word, the word, the byte cursor}. The word is
// loaded big-endian, and bits are taken from the top.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x008070C1, 74 bytes. The cursor in eax, nothing on the stack
// (regparm(3), as huffcoeffs.cpp declares it). With bits left (+0x0), the
// count drops by one and the answer is that bit of the word (+0x4 >> count,
// `shr eax,cl` taking the count modulo 32). Without, the next four bytes at
// +0x8 become the word, most significant first, the cursor moves by four,
// 31 bits are left, and the answer is the top bit. Bare `ret`.
unsigned NFS_REGPARM3 NextBit_8070c1(void* cursor) {
    const unsigned left = At<unsigned>(cursor, 0x0);
    if (left != 0) {
        const unsigned count = left - 1;
        At<unsigned>(cursor, 0x0) = count;
        return (At<unsigned>(cursor, 0x4) >> (count & 31u)) & 1u;
    }
    const unsigned char* const bytes = At<const unsigned char*>(cursor, 0x8);
    unsigned word = bytes[0];
    word = (word << 8) + bytes[1];
    word = (word << 8) + bytes[2];
    word = (word << 8) + bytes[3];
    At<unsigned>(cursor, 0x4) = word;
    At<const unsigned char*>(cursor, 0x8) = bytes + 4;
    At<unsigned>(cursor, 0x0) = 0x1f;
    return word >> 31;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x008070c1, nfs::video::NextBit_8070c1);
NFS_DIAGNOSTIC_CODE(0x008070c1, nfs::video::NextBit_8070c1);
