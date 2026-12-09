#include "core/hook.h"
#include "core/original.h"

// 0x007E88F0 -- the halving search over a table of fixed-width records whose
// first two bytes are the key.
//
// The front end reaches it from three places (0x00569BF0, 0x00591FD0 and
// 0x0059AC60), all of them glyph lookups: the font keeps its characters in a
// table sorted by code, addressed by a stride the font header decides, and a
// code that is not at its expected index falls through to this search.
//
// The shape is the count-driven variant of the binary search rather than the
// lo/hi one. Each turn takes `half = count >> 1`, looks at the record `half`
// strides along, and then either answers, keeps the front half (`count` stays
// `count`, and `count >>= 1` at the bottom makes it `half`), or moves the base
// past the middle record and drops one (`count--`, and the same shift then
// leaves `(count - 1) >> 1`, which is exactly what is left above the middle).
// The two shifts at the bottom of the loop are the same instruction in the
// original -- `shr edx,1` at 0x007E8920 -- which is why the decrement sits in
// the greater-than arm rather than the assignment of a new count.
//
// The key is read with `movzx ecx,WORD PTR [ebp+0x8]` inside the loop, so only
// the low word of the incoming slot is looked at however wide the caller made
// the push; both sides of the subtraction are zero-extended words, and the
// `je`/`jle` pair that follows is therefore an ordinary comparison of two
// sixteen-bit values however the difference is signed.

namespace nfs::frontend {

// 0x007E88F0, 61 bytes, cdecl: the `ret` is bare and the furthest slot the
// body reads is [ebp+0x14], which is the fourth argument.
void* FindRowByWordKey(unsigned short key, void* table, unsigned count,
                       unsigned stride) {
    if (count == 0u) {
        return nullptr;
    }

    unsigned char* base = static_cast<unsigned char*>(table);

    for (;;) {
        unsigned char* const middle = base + (count >> 1) * stride;
        const int difference =
            static_cast<int>(key) -
            static_cast<int>(*reinterpret_cast<const unsigned short*>(middle));

        if (difference == 0) {
            return middle;
        }
        if (difference > 0) {
            base = middle + stride;
            --count;
        }

        count >>= 1;
        if (count == 0u) {
            return nullptr;
        }
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007e88f0, nfs::frontend::FindRowByWordKey);
NFS_DIAGNOSTIC_CODE(0x007e88f0, nfs::frontend::FindRowByWordKey);
