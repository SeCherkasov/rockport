#include "core/hook.h"
#include "core/original.h"

// A look at the next bits of the coefficient decoder's cursor without
// taking them. The cursor is the one video/bitfield.cpp (0x00806FFE) and
// video/bitcursor.cpp (0x008070C1) read: {bits left in the word, the word,
// the byte cursor}, the word loaded big-endian and read from the top.
// Continues video/bitfield.cpp.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00807058, 47 bytes (the database range of 105 bytes also holds a second
// body at 0x00807087, see the log). The cursor in eax (`mov ecx,[eax]` at
// 0x0080705B before any write of eax), the count as the one stack word
// ([ebp+0x8]), edx and ecx not read; bare `ret`, the bits in eax. Nothing
// calls it and no table holds it, so eax is proven by the body alone.
//
// The word is masked to the bits left (`(1 << left) - 1`, `shl edx,cl`
// taking the count modulo 32). With at least `count` left (`jb` at
// 0x00807069 is unsigned), the answer is the masked word shifted down by
// the surplus. Short of bits, the next byte at the byte cursor (not
// advanced) is appended below the masked word and the shift is the surplus
// plus eight. Nothing in the cursor is written.
unsigned NFS_REGPARM3 PeekBits_807058(void* cursor, unsigned /*unused_edx*/,
                                      unsigned /*unused_ecx*/,
                                      unsigned count) {
    const unsigned left = At<unsigned>(cursor, 0x0);
    const unsigned masked =
        ((1u << (left & 31u)) - 1u) & At<unsigned>(cursor, 0x4);
    if (left >= count) {
        return masked >> ((left - count) & 31u);
    }
    const unsigned char next = *At<const unsigned char*>(cursor, 0x8);
    const unsigned shift = left - count + 8u;
    return ((masked << 8) | next) >> (shift & 31u);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00807058, nfs::video::PeekBits_807058);
NFS_DIAGNOSTIC_CODE(0x00807058, nfs::video::PeekBits_807058);
