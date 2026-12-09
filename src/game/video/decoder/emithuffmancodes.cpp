#include "core/hook.h"
#include "core/original.h"

// EmitHuffmanCodes, EA library unit 16.

namespace nfs::video {
// ---------------------------------------------------------------------------
// 0x00808752 -- walk a Huffman tree and write out one code per leaf.
//
// cdecl, six arguments, `ret` with no operand, nothing answered.
//
//   nodes   base of the node array, twelve bytes a node
//   index   which node to descend from
//   codes   one word per symbol
//   lengths one byte per symbol
//   code    the bits collected so far
//   depth   how many of them there are
//
// A node's two children are the words at +0x00 and +0x04. The low bit says
// which kind it is -- set means a leaf -- and the payload is bits 1..7, so
// `(word >> 1) & 0x7F` is either the symbol of a leaf or the index of the next
// node. Seven bits is 128 symbols, which is what the two output arrays hold.
//
// The left child recurses and the right child loops: the original jumps back
// to 0x0080875E after rewriting its own `index` argument slot, which is a tail
// call written as a branch. The loop is kept here rather than turned back into
// recursion, because the depth the original can reach is the depth the stack
// was sized for.
//
// The recursion is reached through its own address rather than by name, so a
// yield or a later replacement of 0x00808752 is followed -- which matters more
// here than usual, since the function's only other caller is 0x00800478.
//
// The stored length is a byte, and both stores compute it in one:
// `mov al,bl / inc al` and `inc bl`. depth+1 wrapping past 255 is the
// original's arithmetic, so the cast is on the sum and not on the addend.
// ---------------------------------------------------------------------------
using WalkFn = void(unsigned*, int, unsigned*, unsigned char*, int, int);

void EmitHuffmanCodes_808752(unsigned* nodes, int index, unsigned* codes,
                             unsigned char* lengths, int code, int depth) {
    for (;;) {
        unsigned* node = nodes + 3 * static_cast<unsigned>(index);

        const unsigned left = node[0];
        if ((left & 1u) != 0u) {
            codes[(left >> 1) & 0x7fu] = static_cast<unsigned>(code * 2);
            lengths[(left >> 1) & 0x7fu] = static_cast<unsigned char>(depth + 1);
        } else {
            ::nfs::Named<WalkFn>(&::nfs::video::EmitHuffmanCodes_808752)(nodes,
                                               static_cast<int>((left >> 1) & 0x7fu),
                                               codes, lengths, code * 2, depth + 1);
        }

        const unsigned right = node[1];
        if ((right & 1u) == 0u) {
            ++depth;
            code = code * 2 + 1;
            index = static_cast<int>((right >> 1) & 0x7fu);
            continue;
        }

        codes[(right >> 1) & 0x7fu] = static_cast<unsigned>(code * 2 + 1);
        lengths[(right >> 1) & 0x7fu] = static_cast<unsigned char>(depth + 1);
        return;
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00808752, nfs::video::EmitHuffmanCodes_808752);
NFS_DIAGNOSTIC_CODE(0x00808752, nfs::video::EmitHuffmanCodes_808752);
