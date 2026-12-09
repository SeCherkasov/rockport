#include "game/stl/algorithms/range_rotation.h"
#include "core/hook.h"

// std::rotate, fifteen instantiations over four element widths.
//
// MSVC 7.1's random-access `_Rotate`: Euclid's algorithm on the shift and the
// length, then that many cycles of the juggling permutation. Seventeen
// instantiations sit in the image; fifteen are here. Of the two left alone,
// one calls out to a helper and one spells its epilogue differently enough
// that it was not read closely enough to claim.
//
// 0x00707380 is the fifteenth, added later, and its element is forty-four
// bytes -- `mov ecx,0xb; rep movs` and `imul edx,edx,0x2c`. It is the one
// whose epilogue looked different: `ebx` is pushed only on the path that does
// any work, so the short path at 0x007074B3 has one `pop` fewer and the two
// returns are not the same three instructions. The body above it is the same
// twelve steps in the same order as the other fourteen.
//
// The bodies differ only in element width and in whether the iterator is a
// bare pointer or a class wrapping one -- the wrapped form spills each step to
// the stack and reloads it, which is why the same source is one hundred and
// fifty bytes in one place and one hundred and eighty-five in another.
//
// Three details are the original's and not tidied away.
//
// The gcd loop leaves the length in place when the shift is zero -- it never
// runs, so `gcd` stays equal to `last - first` and the guard below turns the
// whole call into a no-op. That is how the original avoids dividing by zero,
// and writing the loop any other way would need a test the original does not
// have.
//
// The outer counter walks from gcd down to one, never to zero, so the element
// at `first` is moved by whichever cycle happens to reach it rather than by a
// pass of its own. That is not an off-by-one: with gcd cycles of length
// length/gcd every slot is visited exactly once.
//
// The step forward is `source + shift` while it fits and
// `first + (shift - (last - source))` when it does not, which lands on `first`
// exactly when the step would have reached `last`. The original therefore
// needs the `source == last` test only once, before the inner loop, and so
// does this. Where the original writes that second form as a multiply by
// 0x1fffffff it is computing the same address modulo 2^32, not something else.
//
// Everything here is signed: the original shifts arithmetically, divides with
// `idiv` and branches on `jge`/`jle`.
//
// Native kernels leave the signed GCD in EAX on a no-work path; after
// completed cycles the final decrement leaves zero. Preserve that complete raw
// reply for range wrappers; the existing void semantic clients discard it.

namespace nfs::stl {
namespace {

struct Word {
    unsigned value;
};

using Pair = RotationPair;

using Block = RotationBlock;

struct Chunk {
    unsigned value[11];
};

template <class T>
unsigned Rotate(void* first_raw, void* middle_raw, void* last_raw) {
    T* const first = static_cast<T*>(first_raw);
    T* const middle = static_cast<T*>(middle_raw);
    T* const last = static_cast<T*>(last_raw);

    const int shift = static_cast<int>(middle - first);
    const int length = static_cast<int>(last - first);

    int gcd = length;
    for (int rest = shift; rest != 0;) {
        const int next = gcd % rest;
        gcd = rest;
        rest = next;
    }

    if (gcd >= length || gcd <= 0) {
        return static_cast<unsigned>(gcd);
    }

    for (int cycle = gcd; cycle > 0; --cycle) {
        T* const start = first + cycle;
        T* hole = start;
        T* source = hole + shift == last ? first : hole + shift;
        const T held = *start;
        while (source != start) {
            *hole = *source;
            hole = source;
            source = shift < last - source
                         ? source + shift
                         : first + (shift - (last - source));
        }
        *hole = held;
    }
    return 0;
}

}  // namespace

// Existing void clients preserve their mutation-only interface.
void RotateWords(void* first, void* middle, void* last) {
    Rotate<Word>(first, middle, last);
}

void RotatePairs(void* first, void* middle, void* last) {
    Rotate<Pair>(first, middle, last);
}

void RotateBlocks(void* first, void* middle, void* last) {
    Rotate<Block>(first, middle, last);
}

void RotateChunks(void* first, void* middle, void* last) {
    Rotate<Chunk>(first, middle, last);
}

// Native wrappers return the input middle only on either empty-half path.
// Nonempty replies remain the underlying kernel's raw DWORD, never a pointer.
unsigned RotateWordRange(unsigned* first, unsigned* middle, unsigned* last) {
    if (first == middle || middle == last) return reinterpret_cast<unsigned>(middle);
    return Rotate<Word>(first, middle, last);
}
unsigned RotatePairRange(RotationPair* first, RotationPair* middle, RotationPair* last) {
    if (first == middle || middle == last) return reinterpret_cast<unsigned>(middle);
    return Rotate<Pair>(first, middle, last);
}
unsigned RotateBlockRange(RotationBlock* first, RotationBlock* middle, RotationBlock* last) {
    if (first == middle || middle == last) return reinterpret_cast<unsigned>(middle);
    return Rotate<Block>(first, middle, last);
}

}  // namespace nfs::stl

// Four-byte elements.
NFS_BIND_CODE(0x0040fd20, nfs::stl::RotateWords);
NFS_DIAGNOSTIC_CODE(0x0040fd20, nfs::stl::RotateWords);
NFS_BIND_CODE(0x004e4d90, nfs::stl::RotateWords);
NFS_DIAGNOSTIC_CODE(0x004e4d90, nfs::stl::RotateWords);
NFS_BIND_CODE(0x005e24e0, nfs::stl::RotateWords);
NFS_DIAGNOSTIC_CODE(0x005e24e0, nfs::stl::RotateWords);
NFS_BIND_CODE(0x0066fa80, nfs::stl::RotateWords);
NFS_DIAGNOSTIC_CODE(0x0066fa80, nfs::stl::RotateWords);
NFS_BIND_CODE(0x00707200, nfs::stl::RotateWords);
NFS_DIAGNOSTIC_CODE(0x00707200, nfs::stl::RotateWords);
NFS_BIND_CODE(0x00707500, nfs::stl::RotateWords);
NFS_DIAGNOSTIC_CODE(0x00707500, nfs::stl::RotateWords);
NFS_BIND_CODE(0x00726630, nfs::stl::RotateWords);
NFS_DIAGNOSTIC_CODE(0x00726630, nfs::stl::RotateWords);

// Eight-byte elements.
NFS_BIND_CODE(0x00453690, nfs::stl::RotatePairs);
NFS_DIAGNOSTIC_CODE(0x00453690, nfs::stl::RotatePairs);
NFS_BIND_CODE(0x004c1b80, nfs::stl::RotatePairs);
NFS_DIAGNOSTIC_CODE(0x004c1b80, nfs::stl::RotatePairs);
NFS_BIND_CODE(0x005d1ab0, nfs::stl::RotatePairs);
NFS_DIAGNOSTIC_CODE(0x005d1ab0, nfs::stl::RotatePairs);
NFS_BIND_CODE(0x005d1c00, nfs::stl::RotatePairs);
NFS_DIAGNOSTIC_CODE(0x005d1c00, nfs::stl::RotatePairs);
NFS_BIND_CODE(0x005e2380, nfs::stl::RotatePairs);
NFS_DIAGNOSTIC_CODE(0x005e2380, nfs::stl::RotatePairs);
NFS_BIND_CODE(0x006ced90, nfs::stl::RotatePairs);
NFS_DIAGNOSTIC_CODE(0x006ced90, nfs::stl::RotatePairs);

// Twenty-four-byte elements.
NFS_BIND_CODE(0x0066f8a0, nfs::stl::RotateBlocks);
NFS_DIAGNOSTIC_CODE(0x0066f8a0, nfs::stl::RotateBlocks);

// Forty-four-byte elements.
NFS_BIND_CODE(0x00707380, nfs::stl::RotateChunks);
NFS_DIAGNOSTIC_CODE(0x00707380, nfs::stl::RotateChunks);
