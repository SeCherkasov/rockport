#include "core/hook.h"
#include "core/original.h"
#include "core/field.h"

// Two bodies out of the entry at 0x0081922B. The database calls that entry one
// 732-byte function; it is three, laid end to end -- 0x0081922B, 0x008192A6 and
// 0x00819314 -- each opened by its own `push ebp; mov ebp,esp` and closed by
// its own `leave; ret`. The first two are taken here. The third is not, and the
// note at the foot of this file says why.
//
// Neither of the two calls anything at all. That is worth saying plainly,
// because it makes them the cheapest kind of thing to be sure about: there is
// no convention to get wrong on the way out, no allocator to return a block to
// the wrong place, and nothing that can be right in the disassembler and wrong
// in the game. Both are arithmetic on memory that the caller owns, and both
// belong on the `make diff` stand rather than in a play-through.

namespace nfs::video {

// 0x0081922B. The spread of sixteen bytes read as a four-by-four block, given
// as `16 * sum(x*x) - sum(x) * sum(x)`, shifted down by eight.
//
// The block is not sixteen bytes in a row. The four it reads out of each row
// are at +0, +2, +4 and +6 -- every other byte -- and the next row is two
// `pitch` further on, not one. So the sixteen samples are the corners of an
// eight-by-two-pitch rectangle, which is what reading one channel out of a
// packed pair of channels looks like.
//
// Nothing here can overflow. The sums are at most 16 * 255 and the squares at
// most 16 * 255 * 255, and the answer is never negative -- `16 * sum(x*x)` is
// at least `sum(x) * sum(x)` for sixteen values, with equality only when they
// are all the same. The original shifts the answer down with `shr`, not `sar`,
// which says the same thing about it.
//
// The multiplications are `imul` in the original and unsigned here, which is
// the same bits either way at these magnitudes and cannot be deleted as
// overflow the way a signed `*` could.
unsigned BlockSpread_81922b(const unsigned char* block, int pitch) {
    const int step = pitch + pitch;

    unsigned total = 0;
    unsigned squares = 0;
    const unsigned char* row = block;

    for (int rows = 4; rows != 0; --rows) {
        const unsigned first = row[0];
        const unsigned second = row[2];
        const unsigned third = row[4];
        const unsigned fourth = row[6];

        total += first + second + third + fourth;
        squares += first * first + second * second + third * third +
                   fourth * fourth;

        row += step;
    }

    return ((squares << 4) - total * total) >> 8;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x0081922b, nfs::video::BlockSpread_81922b);
NFS_DIAGNOSTIC_CODE(0x0081922b, nfs::video::BlockSpread_81922b);
