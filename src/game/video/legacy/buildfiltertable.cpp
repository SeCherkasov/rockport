#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::video {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00803E34, 117 bytes. Build the loop-filter response table: clear the
// 0x200 words at context+0x34, centre it at +0x100 words and, for
// i < limit, write centre[-limit-i] = i-limit, centre[-i] = -i,
// centre[i] = i and centre[limit+i] = limit-i. Answers the centre.
// cdecl, bare `ret`.
int* BuildFilterTable_803e34(unsigned char* context, int limit) {
    int* table = At<int*>(context, 0x34);
    int* centre = table + 0x100;
    ::nfs::FillWords(table, 0, 0x200);
    for (int i = 0; i < limit; ++i) {
        centre[-limit - i] = i - limit;
        centre[-i] = -i;
        centre[i] = i;
        centre[limit + i] = limit - i;
    }
    return centre;
}

// 0x008086E6, 108 bytes. Flatten a Huffman tree (nodes of three words:
// word 0 the zero child, word 1 the one child; a child word with bit 0 set
// is a leaf, bits 1..7 its index) into a 64-entry lookup: for each 6-bit
// code, walk from node 0 taking bits high to low until a leaf or all six
// bits are used, and store (depth << 12) | (index << 1) | leaf. The walk
// starts from an uninitialised local whose low byte is cleared first
// (`and eax,0xffffff00`), which leaves node index 0. cdecl, bare `ret`.
void FlattenHuffman_8086e6(const unsigned* tree, unsigned short* out) {
    for (int code = 0; code < 0x40; ++code) {
        unsigned node = 0;
        unsigned depth = 0;
        int shift = 6;
        for (;;) {
            ++depth;
            --shift;
            const unsigned* entry = tree + ((node >> 1) & 0x7fu) * 3;
            node = ((code >> shift) & 1) != 0 ? entry[1] : entry[0];
            if ((node & 1u) != 0 || shift <= 0) {
                break;
            }
        }
        out[code] = static_cast<unsigned short>(
            ((((node >> 1) & 0x7fu) | (depth << 11)) << 1) | (node & 1u));
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00803e34, nfs::video::BuildFilterTable_803e34);
NFS_DIAGNOSTIC_CODE(0x00803e34, nfs::video::BuildFilterTable_803e34);
NFS_BIND_CODE(0x008086e6, nfs::video::FlattenHuffman_8086e6);
NFS_DIAGNOSTIC_CODE(0x008086e6, nfs::video::FlattenHuffman_8086e6);
