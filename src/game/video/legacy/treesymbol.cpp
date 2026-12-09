#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Belongs next to video/hufftree.cpp: reading one symbol of the VP6
// Huffman tree built there -- a six-bit look-up table first, and the tree of
// 12-byte nodes {left, right, -} where the table entry is not a leaf.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The bit reader both sides hold in esi/eax: +0 the bits left in the word,
// +4 the word, +8 the byte cursor.
struct Bits {
    int left;
    unsigned word;
    const unsigned char* cursor;
};

// 0x008070C1 -- one raw bit: the reader in eax, nothing on the stack, bare
// `ret`, the bit in eax. Its first instruction writes ecx.
NFS_PASS_EAX_CDECL_R(0, int, Bit_80717a, (Bits* /*reader*/), 0x008070c1u)

// 0x0080717A, 191 bytes. The reader arrives in esi (`mov ecx,[esi]` is the
// second instruction after the frame), the tree in edi (read at 0x00807219,
// never written) and the look-up table as the one stack word ([ebp+8]).
// cdecl, bare `ret`; answers the symbol in eax.
//
// 0x0080717D..0x008071A4: the next six bits, peeked without moving the
//   cursor -- from the word alone when six are left, otherwise topped up
//   with the byte under the cursor.
// 0x008071A6..0x008071E1: the table entry (16 bits) for them; its top four
//   bits are the length taken off +0; gone below zero, the next big-endian
//   word is loaded and 32 added.
// 0x008071E4..0x008071F2: an entry with bit 0 set is a leaf: the symbol is
//   in bits 1..5.
// 0x008071F4..0x00807233: otherwise bits 1..5 name a tree node; walk one
//   raw bit at a time (0 left, 1 right) until a word with bit 0 set, whose
//   bits 1..7 are the symbol. (The `and ecx,0xFFFFFF01` merge at 0x008071FA
//   puts nothing into bits 1..7, the only ones read.)
unsigned Symbol_80717aBody(Bits* reader, const unsigned* tree,
                           const unsigned short* table) {
    const int left = reader->left;
    const unsigned count = static_cast<unsigned>(left);
    unsigned bits = ((1u << (count & 31u)) - 1u) & reader->word;
    unsigned code;
    if (count >= 6u) {
        code = bits >> ((count - 6u) & 31u);
    } else {
        code = (static_cast<unsigned>(*reader->cursor) | (bits << 8)) >>
               ((count + 2u) & 31u);
    }

    const unsigned short* const slot = table + code;
    reader->left = left - static_cast<int>(*slot >> 12);
    if (reader->left < 0) {
        const unsigned char* const at = reader->cursor;
        const unsigned word = ((((static_cast<unsigned>(at[0]) << 8) +
                                 at[1]) << 8) + at[2]) << 8;
        reader->left += 0x20;
        reader->word = word + at[3];
        reader->cursor = at + 4;
    }

    const unsigned entry = *slot;
    if ((entry & 1u) != 0u) {
        return (entry >> 1) & 0x1fu;
    }
    unsigned node = entry & 0x3eu;
    do {
        const unsigned index = ((node >> 1) & 0x7fu) * 3u;
        node = Bit_80717a(reader) != 0 ? tree[index + 1u] : tree[index];
    } while ((node & 1u) == 0u);
    return (node >> 1) & 0x7fu;
}

}  // namespace

NFS_TAKE_ESI_EDI_CDECL_R(1, unsigned, Symbol_80717a,
                         ([[maybe_unused]] const unsigned short* table),
                         Symbol_80717aBody)

}  // namespace nfs::video

NFS_BIND_CODE(0x0080717a, nfs::video::Symbol_80717a);
NFS_DIAGNOSTIC_CODE(0x0080717a, nfs::video::Symbol_80717a);
