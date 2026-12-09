#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/vectors/spanvector.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::time {
}  // namespace nfs::time



// 0x004DB7F0: the opening of a two-strand span.
//
// The object holds two anchors of its own -- one at +0x90 and one at +0xA0 --
// and an owner at +0x18 whose place sits at +0x90..+0x98 of that owner. The
// body lays two far ends beside the owner's place, a quarter turn either side
// of the heading it is handed, copies both anchors down beside them, and
// leaves the two spans as a length and a direction each.
//
// Three things in it are not a matter of taste and are spelled out where they
// happen: the width guards retain the original FCOMP/FNSTSW/AH-mask order,
// including the raw DWORD store into +0xF8 between FCOMP and FNSTSW. A float
// temporary would quiet a signalling NaN or move the store before a fault.
// The divisor of the first strand is the
// value 0x004DB9FC leaves on the register stack, not the four bytes it stored
// on the way past -- `fst`, not `fstp`.
//
// The two strands are crossed, and it is not a slip of the transcription:
// +0xDC is built out of the first span's length (+0xD0) and scales the second
// strand's direction (+0xC0), while +0xD8 is built out of the second span's
// length (+0xD4) and scales the first (+0xB0). Read 0x004DB9DE against
// 0x004DBA35 and 0x004DB9F0 against 0x004DBA05.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The width the original keeps on the coprocessor stack. A `long double` name
// over an expression built out of floats does not widen it; one wide operand
// per operation does.
inline long double Wide(float value) { return value; }

// 0x0045DED0, the table arc tangent, and 0x0045DB30 / 0x0045DBF0, the sine
// and the cosine of a sixteen-bit packed angle. All three are addresses we
// have replaced, so the calls go through CodeAt: what stands at the address
// is what the original reached. Both trigonometric helpers are handed a whole
// dword and read the low word of it, which is why the argument is an int.
using SineFn = long double(int);
using CosineFn = long double(int);

// 0x0045F340, the distance between two three-component places, and
// 0x004021E0, the difference of two of them into a third. Both replaced.
using DistanceFn = long double(const float*, const float*);
using SubtractFn = float*(float*, const float*, const float*);

// 0x0045CE40 forwards the signed 64-bit counter in EDX:EAX and the
// shift count in ECX. The tail below retains all three register replies.

}  // namespace

// The one body. `ret 0x8` with the object in ecx: thiscall, two stack words.
void NFS_THISCALL BeginSpanPair_4db7f0(void* self, const float* heading,
                                       float width) {
    // Capture the incoming volatile words before any ordinary arithmetic.
    // The original early exits retain EDX and parts of EAX, despite the
    // formal void result. The fresh body must verify no earlier clobber.
    unsigned entryEax;
    unsigned entryEdx;
    asm volatile("" : "=a"(entryEax), "=d"(entryEdx) : : "memory");
    unsigned earlyEcx = (reinterpret_cast<unsigned>(self) & 0xffffff00u) | 1u;

    // Started once. 0x004DB7F6.
    if (At<unsigned char>(self, 0x29u) == 1) {
        unsigned earlyEax = (entryEax & 0xffffff00u) | 1u;
        asm volatile("" : "+a"(earlyEax), "+c"(earlyEcx), "+d"(entryEdx)
                     : : "memory");
        return;
    }
    // 0x004DB803..0x004DB850: the constant is loaded before the incoming
    // width. FCOMP/FNSTSW supplies the original AH masks, including unordered.
    // The raw width store follows the second FCOMP and precedes FNSTSW;
    // a float temporary would quiet SNaN or change the fault/store order.
    unsigned accepted;
    unsigned guardEax = entryEax;
    asm volatile("flds " NFS_ASM_AT(rdata_00897DE4, +0x0, 0x00897de4) "\n\t"
                 "fcomps %[width]\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x41, %%ah\n\t"
                 "jz 3f\n\t"
                 "flds %[width]\n\t"
                 "movl %[width], %%eax\n\t"
                 "fcomps " NFS_ASM_AT(sharedFloat70, +0x0, 0x00897d78) "\n\t"
                 "movl %%eax, 0xf8(%[self])\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x41, %%ah\n\t"
                 "jnz 1f\n\t"
                 "movl $0x428c0000, 0xf8(%[self])\n\t"
                 "1: flds 0xf8(%[self])\n\t"
                 "fcomps " NFS_ASM_AT(sharedAudioAndMathFloat2, +0x0, 0x00897dd0) "\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x5, %%ah\n\t"
                 "jp 2f\n\t"
                 "movl $0x40000000, 0xf8(%[self])\n\t"
                 "2: movl $1, %[accepted]\n\t"
                 "jmp 4f\n\t"
                 "3: movl $0, %[accepted]\n\t"
                 "4:"
                 : [accepted] "=&r"(accepted), "+a"(guardEax)
                 : [width] "m"(width), [self] "r"(self)
                 : "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
                   "st(4)", "st(5)", "st(6)", "st(7)");
    if (accepted == 0) {
        // FNSTSW changed AX only; the original incoming upper half stays.
        asm volatile("" : "+a"(guardEax), "+c"(earlyEcx), "+d"(entryEdx)
                     : : "memory");
        return;
    }

    At<unsigned char>(self, 0x29u) = 1;

    // The heading as a packed angle, and the two quarter turns either side of
    // it. The correction of one is the original's, at 0x004DB870 and
    // 0x004DB88D: it is taken on the low word and applied to the whole answer.
    // 0x004DB85A..0x004DB868: EAX is the heading pointer, and both
    // arguments are MOV/PUSH words. The helper preserves that entry EAX's
    // upper half on its non-interpolation paths; the offsets below use the
    // whole reply. A float call would introduce FP loads and lose this input.
    unsigned facing = reinterpret_cast<unsigned>(heading);
    asm volatile("movl 4(%%eax), %%ecx\n\t"
                 "movl (%%eax), %%edx\n\t"
                 "pushl %%ecx\n\t"
                 "pushl %%edx\n\t"
                 "call " NFS_ASM_CODE(4579024) "\n\t"
                 "leal 8(%%esp), %%esp"
                 : "+&a"(facing)
                 :
                 : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    const unsigned low = facing & 0xffffu;
    const unsigned aheadWord =
        facing + (low + 0x3fffu > 0xffffu ? 0x4001u : 0x3fffu);
    const unsigned behindWord =
        facing - (low >= 0x3fffu ? 0x3fffu : 0x4001u);
    // 0x004DB893 reuses the caller's heading argument as DWORD scratch.
    asm volatile("movl %1, %0" : "+m"(heading) : "r"(aheadWord) : "memory");
    const int ahead = __builtin_bit_cast(int, aheadWord);
    const int behind = __builtin_bit_cast(int, behindWord);

    // 0x004DB8A5..0x004DB8FA: the two Y/Z pairs use FLD/FXCH/FSTP,
    // while both X components and the owner's radius are raw MOV words.
    // Radius reuses the incoming width argument (E+8) at 0x004DB8EA.
    // Keep the reads and stores in this order, including the radius MOV
    // between the first FXCH and the first pair's stores.
    asm volatile("flds 0x94(%[self])\n\t"
                 "movl 0x90(%[self]), %%edx\n\t"
                 "flds 0x98(%[self])\n\t"
                 "movl 0x18(%[self]), %%eax\n\t"
                 "fxch %%st(1)\n\t"
                 "movl 0xa0(%%eax), %%ecx\n\t"
                 "fstps 0x54(%[self])\n\t"
                 "fstps 0x58(%[self])\n\t"
                 "movl %%edx, 0x50(%[self])\n\t"
                 "flds 0xa4(%[self])\n\t"
                 "flds 0xa8(%[self])\n\t"
                 "movl 0xa0(%[self]), %%edx\n\t"
                 "fxch %%st(1)\n\t"
                 "movl %%ecx, %[radius]\n\t"
                 "fstps 0x64(%[self])\n\t"
                 "fstps 0x68(%[self])\n\t"
                 "movl %%edx, 0x60(%[self])"
                 : [radius] "+m"(width)
                 : [self] "r"(self)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");

    // Each reply enters ST0 at full width; FMUL reads the radius DWORD
    // directly, FADD reads the coordinate DWORD, and only FSTP rounds.
    // After each sine, the original reloads the owner between FMUL/FADD.
    void* owner;
    const long double firstSine = ::nfs::CodeAt<SineFn>(0x0045db30u)(ahead);
    asm volatile("fmuls %[radius]\n\t"
                 "movl 0x18(%[self]), %%edx\n\t"
                 "fadds 0x94(%%edx)\n\t"
                 "fstps 0x34(%[self])"
                 : "=&d"(owner)
                 : [radius] "m"(width), [self] "r"(self), "t"(firstSine)
                 : "memory", "st");
    const long double firstCosine = ::nfs::CodeAt<CosineFn>(0x0045dbf0u)(ahead);
    asm volatile("fmuls %[radius]\n\t"
                 "fadds 0x90(%[owner])\n\t"
                 "fstps 0x30(%[self])\n\t"
                 "movl 0x98(%[owner]), %%edx\n\t"
                 "movl %%edx, 0x38(%[self])"
                 :
                 : [radius] "m"(width), [owner] "r"(owner),
                   [self] "r"(self), "t"(firstCosine)
                 : "edx", "memory", "st");
    const long double secondSine = ::nfs::CodeAt<SineFn>(0x0045db30u)(behind);
    asm volatile("fmuls %[radius]\n\t"
                 "movl 0x18(%[self]), %%ecx\n\t"
                 "fadds 0x94(%%ecx)\n\t"
                 "fstps 0x44(%[self])"
                 : "=&c"(owner)
                 : [radius] "m"(width), [self] "r"(self), "t"(secondSine)
                 : "memory", "st");
    const long double secondCosine = ::nfs::CodeAt<CosineFn>(0x0045dbf0u)(behind);
    asm volatile("fmuls %[radius]\n\t"
                 "fadds 0x90(%[owner])\n\t"
                 "fstps 0x40(%[self])\n\t"
                 "movl 0x98(%[owner]), %%edx\n\t"
                 "movl %%edx, 0x48(%[self])"
                 :
                 : [radius] "m"(width), [owner] "r"(owner),
                   [self] "r"(self), "t"(secondCosine)
                 : "edx", "memory", "st");

    // Each span's length, and one added to it. 0x004DB984 and 0x004DB99A.
    At<float>(self, 0xd0u) = static_cast<float>(
        ::nfs::Named<DistanceFn>(&::nfs::math::Distance3)(&At<float>(self, 0x30u),
                                               &At<float>(self, 0x50u)) +
        Constant(NFS_AT(sharedUnitAndBaseInterface)));
    At<float>(self, 0xd4u) = static_cast<float>(
        ::nfs::Named<DistanceFn>(&::nfs::math::Distance3)(&At<float>(self, 0x40u),
                                               &At<float>(self, 0x60u)) +
        Constant(NFS_AT(sharedUnitAndBaseInterface)));

    // Each span as a vector, far end less near end.
    ::nfs::Named<SubtractFn>(&::nfs::math::Subtract3IntoFirst)(&At<float>(self, 0xb0u),
                                           &At<float>(self, 0x30u),
                                           &At<float>(self, 0x50u));
    ::nfs::Named<SubtractFn>(&::nfs::math::Subtract3IntoFirst)(&At<float>(self, 0xc0u),
                                           &At<float>(self, 0x40u),
                                           &At<float>(self, 0x60u));

    // 0x004DB9CD..0x004DBA5A. The first scale is rounded at +0xDC;
    // the second is stored with FST at +0xD8 and stays wide for FDIVR.
    // Each inverse stays on the x87 stack while Y is loaded before X's
    // store. Raw Z words reuse the incoming width parameter (E+8) before
    // their FLD. Keep the +0xE4 clear before the final inverse is popped.
    asm volatile("flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
                 "fdivs 0xf8(%[self])\n\t"
                 "fld %%st(0)\n\t"
                 "fmuls 0xd0(%[self])\n\t"
                 "fmuls " NFS_ASM_AT(sharedMillisecondsPerSecond, +0x0, 0x00894200) "\n\t"
                 "fstps 0xdc(%[self])\n\t"
                 "fmuls 0xd4(%[self])\n\t"
                 "fmuls " NFS_ASM_AT(sharedMillisecondsPerSecond, +0x0, 0x00894200) "\n\t"
                 "fsts 0xd8(%[self])\n\t"
                 "movl 0xb8(%[self]), %%edx\n\t"
                 "fdivrs " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
                 "movl %%edx, %[scratch]\n\t"
                 "flds 0xb4(%[self])\n\t"
                 "fld %%st(1)\n\t"
                 "fmuls 0xb0(%[self])\n\t"
                 "fstps 0xb0(%[self])\n\t"
                 "fmul %%st(1), %%st\n\t"
                 "fstps 0xb4(%[self])\n\t"
                 "flds %[scratch]\n\t"
                 "fmul %%st(1), %%st\n\t"
                 "fstps 0xb8(%[self])\n\t"
                 "movl 0xc8(%[self]), %%eax\n\t"
                 "movl %%eax, %[scratch]\n\t"
                 "fstp %%st(0)\n\t"
                 "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
                 "fdivs 0xdc(%[self])\n\t"
                 "flds 0xc4(%[self])\n\t"
                 "fld %%st(1)\n\t"
                 "fmuls 0xc0(%[self])\n\t"
                 "fstps 0xc0(%[self])\n\t"
                 "fmul %%st(1), %%st\n\t"
                 "fstps 0xc4(%[self])\n\t"
                 "flds %[scratch]\n\t"
                 "fmul %%st(1), %%st\n\t"
                 "fstps 0xc8(%[self])\n\t"
                 "movl $0, 0xe4(%[self])\n\t"
                 "fstp %%st(0)"
                 : [scratch] "+m"(width)
                 : [self] "r"(self)
                 : "eax", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");

    At<unsigned>(self, 0xe8u) = 0;
    // 0x004DBA62..0x004DBA75: keep the complete counter reply and the
    // helper's ECX through two distinct byte stores, then the low-word store.
    // An unsigned reply alias would discard EDX; C++ byte assignments
    // may merge/reorder this publication. The call has no stack arguments.
    unsigned clockLow;
    unsigned clockHigh;
    unsigned clockEcx;
    asm volatile("call " NFS_ASM_CODE(4574784) "\n\t"
                 "movb $0, 0xe0(%[self])\n\t"
                 "movb $0, 0xe1(%[self])\n\t"
                 "movl %%eax, 0xf0(%[self])"
                 : "=&a"(clockLow), "=&d"(clockHigh), "=&c"(clockEcx)
                 : [self] "r"(self)
                 : "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
                   "st(4)", "st(5)", "st(6)", "st(7)");
    // The last boundary keeps all three reply words live. Verify the final
    // frame restoration in the fresh body.
    asm volatile("" : "+a"(clockLow), "+d"(clockHigh), "+c"(clockEcx)
                 : : "memory");
}

}  // namespace nfs::math

NFS_BIND_CODE(0x004db7f0, nfs::math::BeginSpanPair_4db7f0);
NFS_DIAGNOSTIC_CODE(0x004db7f0, nfs::math::BeginSpanPair_4db7f0);
