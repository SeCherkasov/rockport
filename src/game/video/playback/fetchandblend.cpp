#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
}  // namespace nfs::video



// Two bodies out of the 0x00816905..0x008187BB band. Almost nothing in that
// band can be taken: what stands there is whole-register MMX arithmetic on
// mm0..mm7 with no `emms` of its own -- the caller owns the x87 tag word
// across those kernels -- and reproducing one means writing the same
// instructions rather than the same meaning. The two below are the exception.
// Each opens a scratch block on the stack, hands it to one kernel to be
// filled, and hands it eight bytes in to a second. Neither touches a vector
// register itself, and neither has a branch.
//
// Both are the first body of a database entry that spans several functions:
// 0x00817D6F runs to 0x00817DB3 and 0x008185F1 to 0x00818637, and what
// follows each is the chooser that calls it. The choosers stay foreign. What
// can be read of them is where these five arguments come from, and it is
// worth writing down because it is the only evidence about their types:
// the first is a pointer the chooser decrements by one for some cases, the
// second is a scratch block of the chooser's own, the third is a length it
// compares two pointers against, and the last two are rows of the tables at
// 0x0090B440, 0x0090B540, 0x0090B770 and 0x0090B870, indexed by a small
// number and 0x20 or 0x40 wide.
//
// The scratch block is 0x100 bytes and the second call starts eight bytes
// into it. That eight is also handed to the second kernel four times over,
// and in 0x00817D6F the original carries it from before the first call to
// after it in edx -- MSVC knew the kernel does not write edx. Spelling the
// eight out here loses nothing: the value handed over is the same value.
//
// Every call is written as `CodeAt` on the address the original names. All
// four targets end in a plain `ret`, and the original takes 0x38 off the
// stack for the fourteen arguments of the two calls together, which is what
// says they are cdecl.

namespace nfs::video {

// 0x00817D6F. Fills the scratch block through the kernel at 0x0081788D, from
// `pitch` bytes before `source`, and reads it back out through the one at
// 0x00817960 into `destination`.
void FetchAndBlend_817d6f(const unsigned char* source, void* destination,
                          int pitch, const void* firstRow,
                          const void* secondRow) {
    unsigned char block[0x100];

    ::nfs::CodeAt<void(const unsigned char*, void*, int, int, int, int,
                       const void*)>(0x0081788du)(source - pitch, block, pitch,
                                                  1, 0xb, 8, firstRow);

    ::nfs::CodeAt<void(const void*, void*, int, int, int, int, const void*)>(0x00817960u)(block + 8, destination, 8, 8, 8, 8, secondRow);
}

// 0x008185F1. The same shape one band along, for the other block width: the
// filling kernel is 0x0081810F and the reading one is 0x008181AE. The only
// difference in the code is that this one has no register to carry the eight
// in and writes it out as an immediate each time.
void FetchAndBlend_8185f1(const unsigned char* source, void* destination,
                          int pitch, const void* firstRow,
                          const void* secondRow) {
    unsigned char block[0x100];

    ::nfs::CodeAt<void(const unsigned char*, void*, int, int, int, int,
                       const void*)>(0x0081810fu)(source - pitch, block, pitch,
                                                  1, 0xb, 8, firstRow);

    ::nfs::CodeAt<void(const void*, void*, int, int, int, int, const void*)>(0x008181aeu)(block + 8, destination, 8, 8, 8, 8, secondRow);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00817d6f, nfs::video::FetchAndBlend_817d6f);
NFS_DIAGNOSTIC_CODE(0x00817d6f, nfs::video::FetchAndBlend_817d6f);
NFS_BIND_CODE(0x008185f1, nfs::video::FetchAndBlend_8185f1);
NFS_DIAGNOSTIC_CODE(0x008185f1, nfs::video::FetchAndBlend_8185f1);
