#if defined(__x86_64__)
#include "game/math/scalar/random.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/random_state.h"
#include "game/math/scalar/sine.h"
namespace nfs::math {
constinit GameRandomStateStorage gameRandomState = {0x12345678u, 0u};
namespace {
unsigned Step(unsigned bound) {
    unsigned& seed = RandomSeed(); const unsigned old = seed;
    const unsigned c = old ^ 0x1d872b41u; const unsigned t = c ^ (c >> 5);
    seed = (t << 27) ^ t ^ c; return old % bound;
}
}
unsigned RandomBelow(unsigned bound) {
    return bound == 0 ? 0 : Step(bound);
}
unsigned RandomOneBased(unsigned bound) {
    return RandomBelow(bound) + 1u;
}
Calculation RandomScaled(float scale) {
    const unsigned remainder = Step(0x7fffffffu);
    return WithPrecision([&]<class Real>() -> Calculation {
        // FILD loads the integer exactly; only the following multiply is
        // rounded to PC24, so do not round the integer before multiplying.
        const Calculation product = IntegerFloatProduct<Real>(int(remainder), scale);
        return RoundCalculation<Real>(product * Calculation(0x1p-31f));
    });
}
Calculation CosineOfPackedAngle(unsigned angle) {
    return SineOfPackedAngle(static_cast<unsigned short>(angle + 0x4000u));
}
}

#else
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/math/scalar/random_state.h"
#include "game/math/scalar/random.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/scalar/sine.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Batch 11, the scalar third of it: the two faces of the game's xorshift
// generator and the cosine that rides on the restored sine.
//
// The generator's state is one word at 0x008EC4E0. Both entry points share
// the recurrence: c = seed ^ 0x1D872B41, t = c ^ (c >> 5), and the next
// seed is (t << 27) ^ t ^ c. What differs is what the caller gets back --
// the remainder against the caller's bound, or the remainder against
// 0x7FFFFFFF pushed through the x87 stack and scaled.

namespace nfs::math {
namespace randomdetail {

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The shared step: answers the remainder of the OLD seed against the bound
// and leaves the new seed behind.
inline unsigned Step(unsigned bound) {
    unsigned& seed = RandomSeed();
    const unsigned old = seed;
    const unsigned c = old ^ 0x1d872b41u;
    const unsigned t = c ^ (c >> 5);
    seed = (t << 27) ^ t ^ c;
    return old % bound;
}

}  // namespace randomdetail

// 0x0045DA30. A zero bound answers zero WITHOUT touching the seed -- the
// original's early return sits before the load of 0x008EC4E0.
unsigned RandomBelow(unsigned bound) {
    if (bound == 0u) {
        return 0u;
    }
    return randomdetail::Step(bound);
}

unsigned RandomOneBased(unsigned bound) {
    return RandomBelow(bound) + 1u;
}

// 0x0045DA70. The remainder against 0x7FFFFFFF is loaded as a SIGNED word
// and, were it negative, 2^32 from 0x00891214 would be added -- the branch
// is dead (the remainder tops out at 0x7FFFFFFE) but it is in the bytes and
// stays. The multiplies run in the original's order, by the argument first
// and by 1/2^31 from 0x00894158 second, and nothing is stored in between:
// long doubles keep the x87 width the original never narrows.
long double RandomScaled(float scale) {
    const int remainder =
        static_cast<int>(randomdetail::Step(0x7fffffffu));
    long double value = static_cast<long double>(remainder);
    if (remainder < 0) {
        value += static_cast<long double>(randomdetail::Constant(NFS_AT_INT(sharedUnsigned32WrapFloat)));
    }
    value *= static_cast<long double>(scale);
    value *= static_cast<long double>(randomdetail::Constant(NFS_AT_INT(rdata_00894158)));
    return value;
}

// 0x0045DBF0. Publish the full wrapped DWORD in the actual argument slot,
// then tail into the canonical sine without an extra return or FP operation.
// The sine performs its own low-WORD reduction and leaves a wide ST0 reply.
long double CosineOfPackedAngle(unsigned angle) {
    asm volatile("movl %0, %%eax\n\t"
                 "addl $0x4000, %%eax\n\t"
                 "movl %%eax, %0\n\t"
                 "jmp " NFS_ASM_CODE(4578096)  // 0x0045DB30
                 : "+m"(angle)
                 :
                 : "eax", "cc", "memory");
    __builtin_unreachable();
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0045da30, nfs::math::RandomBelow);
NFS_DIAGNOSTIC_CODE(0x0045da30, nfs::math::RandomBelow);
NFS_BIND_CODE(0x0045da70, nfs::math::RandomScaled);
NFS_DIAGNOSTIC_CODE(0x0045da70, nfs::math::RandomScaled);
// 0x004692E0 is a bare jmp onto 0x0045DA70; the address takes the same
// implementation directly. Its old thiscall relay wrapper handed the
// target garbage in place of the stack argument -- deleted with this.
NFS_BIND_CODE(0x004692e0, nfs::math::RandomScaled);
NFS_DIAGNOSTIC_CODE(0x004692e0, nfs::math::RandomScaled);
NFS_BIND_CODE(0x0045dbf0, nfs::math::CosineOfPackedAngle);
NFS_DIAGNOSTIC_CODE(0x0045dbf0, nfs::math::CosineOfPackedAngle);

NFS_BIND_CODE(0x00604cb0, nfs::math::RandomOneBased);
NFS_DIAGNOSTIC_CODE(0x00604cb0, nfs::math::RandomOneBased);

#endif
