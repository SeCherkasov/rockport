#include "game/math/calculation.h"
#if !defined(__i386__)
#define NFS_THISCALL
#endif
#if defined(__i386__)
#include "core/hook.h"
#include "core/original.h"
#endif

namespace nfs::b15 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace

}  // namespace nfs::b15

namespace nfs::math {

// ============================================================== math ====

// 0x004011C0, and 0x007620B0 byte for byte. out = {v[0], v[1], v[2], w}.
// Sixteen bytes of stack are filled from v and w before the first store into
// out, so out == v is safe and the original means it to be.
//
// The original returns the destination: the last thing it puts in eax
// is the out pointer, and its callers dereference it right after the
// call. A void replacement drops that -- the same defect that crashed
// 0x0077A740 in a challenge. See `make retval`.
void* MakePoint_4011c0(void* out, const void* v, unsigned w) {
    const unsigned* const source = static_cast<const unsigned*>(v);
    const unsigned x = source[0];
    const unsigned y = source[1];
    const unsigned z = source[2];
    unsigned* const target = static_cast<unsigned*>(out);
    target[0] = x;
    target[1] = y;
    target[2] = z;
    target[3] = w;
    return out;
}

}  // namespace nfs::math

namespace nfs::math {

// =========================================================== unknown ====

using nfs::b15::At;

// 0x0045D9A0. One step of the xorshift the game uses for its own randoms,
// with the answer taken modulo a bound. The division is UNSIGNED and comes
// first: the remainder of the OLD state is the answer, and only then is the
// state stirred. A zero bound answers zero and leaves the state alone.
unsigned RandomBelow_45d9a0(unsigned bound, unsigned* state) {
    if (bound == 0u) {
        return 0u;
    }
    const unsigned old = *state;
    const unsigned answer = old % bound;
    const unsigned mixed = old ^ 0x1d872b41u;
    const unsigned folded = (mixed >> 5) ^ mixed;
    *state = ((folded << 27) ^ folded) ^ mixed;
    return answer;
}

// 0x006515D0, and 0x0046BFD0 byte for byte. The first word of the object and
// its +0x2C, written as a pair; the destination comes back in eax.
void* NFS_THISCALL PairOut_6515d0(void* self, void* out) {
    At<unsigned>(out, 0x0) = At<unsigned>(self, 0x0);
    At<unsigned>(out, 0x4) = At<unsigned>(self, 0x2c);
    return out;
}

}  // namespace nfs::math

// ======================================================= registration ====

#if defined(__i386__)
NFS_BIND_CODE(0x004011c0, nfs::math::MakePoint_4011c0);
NFS_DIAGNOSTIC_CODE(0x004011c0, nfs::math::MakePoint_4011c0);
NFS_BIND_CODE(0x007620b0, nfs::math::MakePoint_4011c0);
NFS_DIAGNOSTIC_CODE(0x007620b0, nfs::math::MakePoint_4011c0);
NFS_BIND_CODE(0x0045d9a0, nfs::math::RandomBelow_45d9a0);
NFS_DIAGNOSTIC_CODE(0x0045d9a0, nfs::math::RandomBelow_45d9a0);
NFS_BIND_CODE(0x006515d0, nfs::math::PairOut_6515d0);
NFS_DIAGNOSTIC_CODE(0x006515d0, nfs::math::PairOut_6515d0);
NFS_BIND_CODE(0x0046bfd0, nfs::math::PairOut_6515d0);
NFS_DIAGNOSTIC_CODE(0x0046bfd0, nfs::math::PairOut_6515d0);

#endif
