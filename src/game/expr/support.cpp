#include "game/math/scalar/rounding.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/math/curves/curve_basis_tables.h"

// The tail of the expression evaluator's support code, 0x005CC000..0x005CE300.
//
// Three unrelated things share the range, and they are kept in one file because
// the image keeps them in one run.
//
// The first is the math library the evaluator is seeded with. Their names are
// not guessed: 0x005D7B70, restored in expr/mathbuiltins.cpp, registers all
// twenty-two of them from string constants that are still in .rdata, and the
// pairing of address to name is fixed there. Every one of them has the same
// outward shape -- the float arrives on the stack, the answer is stored back
// over that same argument slot and read from it into eax. So the answer travels
// as the four bytes of a float in eax, not on the x87 stack, and the return
// type here is the raw word rather than `float`; a float return would leave it
// in st(0) and the evaluator would read whatever the slot happened to hold.
// Writing back over the caller's slot is not reproduced: the two dispatchers
// that reach these (0x005D5BF0 and 0x005D5C30) discard it with `add esp`.
//
// The second is a small pile of leaves the evaluator's neighbours use: a bump
// allocator over a 0xFF8-byte arena, a linear and an open-addressed lookup over
// the same sixteen-byte record, and two bit reversals.
//
// The third is 0x005CD0D0 with 0x005CD130 and 0x005CD1A0, which together lay a
// run of consecutive numbers into an implicit binary tree: the array index is
// the heap position and the value stored is the number that belongs there.

namespace nfs::hash {
// hash64buffer.cpp, both 0x00451A30 and 0x005CC2D0. The buffer arrives in eax.
unsigned long long __attribute__((regparm(1)))
Hash64Buffer(const void* buffer, unsigned length, unsigned seedLow,
             unsigned seedHigh);
}  // namespace nfs::hash

namespace nfs::expr {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The four bytes of a float, which is how every builtin below answers.
unsigned Word(float value) {
    union {
        float    number;
        unsigned word;
    } cast;
    cast.number = value;
    return cast.word;
}

// 0x007C99D0 and 0x007C9880, floor and ceil of a double. Both are cdecl with
// the argument on the stack and the answer in st(0), which is what the three
// builtins that use them do by hand: widen the float to a double into a slot
// they open themselves, call, then narrow the answer back.
double RoundDown(double value) {
    return math::RoundDown(value);
}

double RoundUp(double value) {
    return math::RoundUp(value);
}

}  // namespace

// ---------------------------------------------------------------------------
// The hash wrapper
// ---------------------------------------------------------------------------

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using Hash64BufferFn = decltype(::nfs::hash::Hash64Buffer);

// The same guard shape as 0x005CCBD0 (shapes19.cpp), with the two seed words
// taken from the caller instead of written into the instruction stream. Both
// halves of the answer are cleared on the refused path, not just eax, so the
// result is the whole sixty-four bits.
unsigned long long HashOrZeroSeeded_5ccc00(const void* buffer, unsigned length,
                                           unsigned seedLow, unsigned seedHigh) {
    if (buffer == nullptr || length == 0u) {
        return 0ull;
    }
    return ::nfs::Named<Hash64BufferFn>(&::nfs::hash::Hash64Buffer)(buffer, length, seedLow,
                                               seedHigh);
}

// ---------------------------------------------------------------------------
// The math builtins
// ---------------------------------------------------------------------------

// `fsin`. The instruction is written out rather than left to the compiler
// because the original makes no call there and because nothing else
// gives the same bits.
unsigned Sin_5ccd60(float value) {
    float result;
    __asm__("fsin" : "=t"(result) : "0"(value));
    return Word(result);
}

unsigned Cos_5ccd70(float value) {
    float result;
    __asm__("fcos" : "=t"(result) : "0"(value));
    return Word(result);
}

// `fptan` answers with two values -- the tangent and a pushed 1.0 above it --
// and the original drops the 1.0 with `fstp st(0)`. The pair has to stay inside
// one asm block: between the two instructions the stack is one deeper than
// either end, which no constraint can describe.
unsigned Tan_5ccd80(float value) {
    float result;
    __asm__("fptan\n\t"
            "fstp %%st(0)"
            : "=t"(result)
            : "0"(value)
            : "st(1)");
    return Word(result);
}

// `fpatan` answers atan(st(1)/st(0)), and the original pushes an exact 1.0 as
// the denominator.
unsigned Atan_5ccde0(float value) {
    float result;
    __asm__("fld1\n\t"
            "fpatan"
            : "=t"(result)
            : "0"(value)
            : "st(1)");
    return Word(result);
}

// The same instruction with a denominator of its own. The first argument is
// loaded first and so ends up in st(1), which is the numerator.
unsigned Atan2_5cce00(float first, float second) {
    float result;
    __asm__("fpatan" : "=t"(result) : "0"(second), "u"(first) : "st(1)");
    return Word(result);
}

// 2^x built out of `f2xm1`, which answers only for a fraction: the exponent is
// split into its integral part, kept for `fscale`, and the remainder, which is
// what `f2xm1` is handed. Three x87 slots are live in the middle of it.
unsigned Exp_5cce80(float value) {
    float result;
    __asm__("fldl2e\n\t"
            "fmulp %%st, %%st(1)\n\t"
            "fld %%st(0)\n\t"
            "frndint\n\t"
            "fxch %%st(1)\n\t"
            "fsub %%st(1), %%st\n\t"
            "f2xm1\n\t"
            "fld1\n\t"
            "faddp %%st, %%st(1)\n\t"
            "fscale\n\t"
            "fstp %%st(1)"
            : "=t"(result)
            : "0"(value)
            : "st(1)", "st(2)");
    return Word(result);
}

// `fyl2x` answers st(1)*log2(st(0)), so a natural logarithm is log2 scaled by
// ln 2. The constant is loaded by `fldln2` inside the block: written as a C
// literal it would be a double, and the eleven bits the x87 constant has beyond
// that are exactly what the original multiplies by.
unsigned Log_5cceb0(float value) {
    float result;
    __asm__("fldln2\n\t"
            "fxch %%st(1)\n\t"
            "fyl2x"
            : "=t"(result)
            : "0"(value)
            : "st(1)");
    return Word(result);
}

unsigned Log10_5cced0(float value) {
    float result;
    __asm__("fldlg2\n\t"
            "fxch %%st(1)\n\t"
            "fyl2x"
            : "=t"(result)
            : "0"(value)
            : "st(1)");
    return Word(result);
}

unsigned Sqrt_5ccf30(float value) {
    float result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return Word(result);
}

unsigned Abs_5ccf60(float value) {
    float result;
    __asm__("fabs" : "=t"(result) : "0"(value));
    return Word(result);
}

unsigned Ceil_5ccf40(float value) {
    return Word(static_cast<float>(RoundUp(value)));
}

unsigned Floor_5ccf70(float value) {
    return Word(static_cast<float>(RoundDown(value)));
}

// Rounding to nearest, done by pushing the value half a unit away from zero and
// flooring. The sign test is `fcomp` against zero followed by `test ah,0x5`,
// which reads C0 and C2 together: -0.5 is taken only when C0 alone is set, that
// is on an ordered less-than. Equal, greater and unordered all take +0.5, and
// `value < 0.0f` says the same thing about a NaN.
//
// The sum is formed in the x87's own width and only then narrowed to the double
// the call takes, which is what `fld`/`fadd`/`fstp QWORD` do in the original.
unsigned Round_5ccf90(float value) {
    const float half = value < 0.0f ? -0.5f : 0.5f;
    const double shifted = static_cast<long double>(value) +
                           static_cast<long double>(half);
    return Word(static_cast<float>(RoundDown(shifted)));
}

// ---------------------------------------------------------------------------
// The two logical operators of the evaluator
// ---------------------------------------------------------------------------

// Both operands are compared against 0.0 with `fucompp` and `test ah,0x44`,
// which is C3 and C2: only an ordered equality clears the flag, so a NaN counts
// as true, and so does `!= 0.0f`. The answer is a float again -- 1.0 or 0.0 --
// handed back as its word.
unsigned LogicalAnd_5cd020(float first, float second) {
    const bool left = first != 0.0f;
    const bool right = second != 0.0f;
    return (left && right) ? 0x3f800000u : 0x00000000u;
}

unsigned LogicalOr_5cd070(float first, float second) {
    const bool left = first != 0.0f;
    const bool right = second != 0.0f;
    return (left || right) ? 0x3f800000u : 0x00000000u;
}

// ---------------------------------------------------------------------------
// Bit and byte work
// ---------------------------------------------------------------------------

// The low `count` bits set. `shl` takes the shift modulo thirty-two and the
// original leans on that; the mask is written out so that the same thing
// happens here without leaving the shift undefined.
unsigned LowBitMask_5cd0c0(unsigned count) {
    return (1u << (count & 31u)) - 1u;
}

// A run of `count` bits taken from the bottom of the word and put back the
// other way about.
unsigned ReverseBits_5cd910(unsigned value, int count) {
    unsigned result = 0u;
    for (int taken = 0; taken < count; ++taken) {
        result = (result + result) | ((value >> (taken & 31)) & 1u);
    }
    return result;
}

// The same for a byte. The original clears al alone and never writes the rest
// of eax, so the answer is a byte wide.
//
// The shift is masked by thirty-one and not by seven: `shr bl,cl` takes its
// count modulo thirty-two even though what it shifts is a byte, so a count past
// the eighth bit brings in zeroes rather than wrapping back to the bottom.
unsigned char ReverseBits_5cd940(unsigned char value, int count) {
    unsigned char result = 0u;
    for (int taken = 0; taken < count; ++taken) {
        const unsigned bit =
            (static_cast<unsigned>(value) >> (taken & 31)) & 1u;
        result = static_cast<unsigned char>((result << 1) | bit);
    }
    return result;
}

// Four bytes turned end for end in place. The original walks two pointers
// towards each other and so does exactly two exchanges; the loop is written out
// because at -O3 anything shaped like a copy loop becomes a runtime call, and
// the original makes no call there. Its guard -- a refusal when the pointer is
// within three bytes of the top of the address space -- is not reproduced: it
// cannot be expressed without forming the pointer the comparison needs.
void ReverseBytes_5cd970(unsigned char* bytes) {
    const unsigned char first = bytes[0];
    const unsigned char last = bytes[3];
    bytes[0] = last;
    bytes[3] = first;

    const unsigned char second = bytes[1];
    const unsigned char third = bytes[2];
    bytes[1] = third;
    bytes[2] = second;
}

// ---------------------------------------------------------------------------
// Laying a run of numbers into an implicit binary tree
// ---------------------------------------------------------------------------

// How many of `count` nodes belong to the left subtree of a tree kept as
// shallow as it can be. `depth` is the smallest whose full tree holds them all;
// `missing` is how many leaves that full tree is short of; the left subtree
// takes half the full tree less the leaves it has to give up, and at most a
// quarter of them are its own to give.
unsigned LeftCount_5cd0d0(unsigned count) {
    if (count <= 1u) {
        return 0u;
    }

    unsigned depth = 1u;
    do {
        ++depth;
    } while (((1u << (depth & 31u)) - 1u) < count);

    const unsigned missing = (1u << (depth & 31u)) - count - 1u;
    unsigned spare = 1u << ((depth - 2u) & 31u);
    if (spare >= missing) {
        spare = missing;
    }
    return (1u << ((depth - 1u) & 31u)) - missing + spare - 1u;
}

// `numbers[index]` is the heap position, the value written is the number that
// belongs at it. The left subtree is recursed into; the right one is the same
// call with the arguments advanced, which the original writes as a loop.
void FillBalanced_5cd130(unsigned* numbers, unsigned count, unsigned first,
                         unsigned index) {
    while (count != 0u) {
        if (count == 1u) {
            numbers[index] = first;
            return;
        }

        const unsigned left = LeftCount_5cd0d0(count);
        numbers[index] = first + left;
        FillBalanced_5cd130(numbers, left, first, index + index + 1u);

        count = count - left - 1u;
        first = first + left + 1u;
        index = index + index + 2u;
    }
}

// The whole run, from the root.
void FillBalancedRoot_5cd1a0(unsigned* numbers, unsigned count) {
    FillBalanced_5cd130(numbers, count, 0u, 0u);
}

// ---------------------------------------------------------------------------
// A reference count and a bump allocator
// ---------------------------------------------------------------------------

// One reference let go, and whether that was the last. eax is written in full
// before `sete` touches its low byte, so the answer is a whole word.
unsigned NFS_THISCALL ReleaseRef_5cd1f0(void* self) {
    return (--At<unsigned>(self, 0x0) == 0u) ? 1u : 0u;
}

// The arena is the object itself: the block handed out starts eight bytes in,
// past the two words of header, and the second of them is how far the mark has
// travelled. Nothing is checked -- the caller asks how much room is left first.
void* NFS_THISCALL Allocate_5cd200(void* self, unsigned size) {
    const unsigned used = At<unsigned>(self, 0x4);
    void* const block = static_cast<unsigned char*>(self) + used + 0x8;
    At<unsigned>(self, 0x4) = used + size;
    return block;
}

// How much of the arena's 0xFF8 bytes is still unspent.
unsigned NFS_THISCALL Remaining_5cd220(void* self) {
    return 0xff8u - At<unsigned>(self, 0x4);
}

// The same pair over a handle: the arena is reached through the pointer at the
// front of the object rather than being the object.
void* NFS_THISCALL Allocate_5cd260(void* self, unsigned size) {
    void* const arena = At<void*>(self, 0x0);
    const unsigned used = At<unsigned>(arena, 0x4);
    void* const block = static_cast<unsigned char*>(arena) + used + 0x8;
    At<unsigned>(arena, 0x4) = used + size;
    return block;
}

unsigned NFS_THISCALL Remaining_5cd280(void* self) {
    void* const arena = At<void*>(self, 0x0);
    return 0xff8u - At<unsigned>(arena, 0x4);
}

// A handle copied and the count of what it names raised. The answer is the
// object written into, which is what a copy constructor leaves in eax.
void* NFS_THISCALL CopyRetain_5cd250(void* self, void* source) {
    void* const held = At<void*>(source, 0x0);
    ++At<unsigned>(held, 0x0);
    At<void*>(self, 0x0) = held;
    return self;
}

// ---------------------------------------------------------------------------
// The sixteen-byte record and the three ways it is looked up
// ---------------------------------------------------------------------------
//
// The record is {first, second, hash, value}; a null value means the slot has
// never been filled. The container carries the table at +0x00, one less than
// its length at +0x04 -- it is a power of two and the field doubles as the
// wrapping mask -- and how many slots are filled at +0x08.

// Where a record belongs, found by open addressing: the slot its hash names, or
// the first filled one after it whose key pair matches, or the first empty slot
// reached on the way. Nothing is inserted here, and a full table does not
// terminate -- the caller keeps it from filling.
unsigned NFS_THISCALL ProbeSlot_5cd2d0(void* self, void* record) {
    unsigned char* const table = At<unsigned char*>(self, 0x0);
    const unsigned mask = At<unsigned>(self, 0x4);

    unsigned index = At<unsigned>(record, 0x8) & mask;
    if (At<void*>(table + index * 0x10, 0xc) == nullptr) {
        return index;
    }

    const unsigned first = At<unsigned>(record, 0x0);
    const unsigned second = At<unsigned>(record, 0x4);
    for (;;) {
        unsigned char* const slot = table + index * 0x10;
        if (At<unsigned>(slot, 0x0) == first && At<unsigned>(slot, 0x4) == second) {
            return index;
        }
        index = (index + 1u) & mask;
        if (At<void*>(table + index * 0x10, 0xc) == nullptr) {
            return index;
        }
    }
}

// A straight walk over the same table, keyed on the hash alone. The bound is
// the +0x04 field itself and the comparison is `jbe`, so the last slot it looks
// at is table[+0x04] -- one past what the field's other use as a mask would
// suggest. A miss answers null; a hit whose value has gone answers the address
// of a shared zero float, which is a branch the walk's own test rules out.
void* NFS_THISCALL FindByKey_5cd320(void* self, unsigned key) {
    unsigned char* const table = At<unsigned char*>(self, 0x0);
    const unsigned last = At<unsigned>(self, 0x4);

    for (unsigned index = 0u; index <= last; ++index) {
        unsigned char* const slot = table + index * 0x10;
        if (At<void*>(slot, 0xc) != nullptr && At<unsigned>(slot, 0x8) == key) {
            void* const value = At<void*>(table + index * 0x10, 0xc);
            return value != nullptr ? value
                                    : reinterpret_cast<void*>(NFS_AT_INT(sharedZeroSentinel));
        }
    }
    return nullptr;
}

// The same walk keyed on the pair instead of the hash.
void* NFS_THISCALL FindByPair_5cd370(void* self, unsigned first,
                                     unsigned second) {
    unsigned char* const table = At<unsigned char*>(self, 0x0);
    const unsigned last = At<unsigned>(self, 0x4);

    for (unsigned index = 0u; index <= last; ++index) {
        unsigned char* const slot = table + index * 0x10;
        if (At<void*>(slot, 0xc) != nullptr &&
            At<unsigned>(slot, 0x0) == first &&
            At<unsigned>(slot, 0x4) == second) {
            void* const value = At<void*>(table + index * 0x10, 0xc);
            return value != nullptr ? value
                                    : reinterpret_cast<void*>(NFS_AT_INT(sharedZeroSentinel));
        }
    }
    return nullptr;
}

// A run of records inserted, each where the probe puts it. A record that lands
// on a slot already filled is dropped rather than replacing it, and the count
// at +0x08 rises only for the ones that were taken. The value is written first
// and the rest of the record after it, which is the order the original stores
// in.
void NFS_THISCALL InsertAll_5cd3d0(void* self, unsigned count, void* records) {
    if (count == 0u) {
        return;
    }

    unsigned char* source = static_cast<unsigned char*>(records);
    do {
        const unsigned index = ProbeSlot_5cd2d0(self, source);
        unsigned char* const slot = At<unsigned char*>(self, 0x0) + index * 0x10;
        if (At<void*>(slot, 0xc) == nullptr) {
            ::nfs::StoreWord<unsigned>(slot, 0xc, At<unsigned>(source, 0xc));
            At<unsigned>(slot, 0x0) = At<unsigned>(source, 0x0);
            At<unsigned>(slot, 0x4) = At<unsigned>(source, 0x4);
            At<unsigned>(slot, 0x8) = At<unsigned>(source, 0x8);
            ++At<unsigned>(self, 0x8);
        }
        source += 0x10;
        --count;
    } while (count != 0u);
}

// Two words of its own and a sixteen-byte record copied in behind them.
void* NFS_THISCALL Construct_5cd8c0(void* self, unsigned first, unsigned second,
                                    void* record) {
    At<unsigned>(self, 0x0) = first;
    At<unsigned>(self, 0x4) = second;
    At<unsigned>(self, 0x8) = At<unsigned>(record, 0x0);
    At<unsigned>(self, 0xc) = At<unsigned>(record, 0x4);
    At<unsigned>(self, 0x10) = At<unsigned>(record, 0x8);
    At<unsigned>(self, 0x14) = At<unsigned>(record, 0xc);
    return self;
}

// ---------------------------------------------------------------------------
// Three tables chosen by one field
// ---------------------------------------------------------------------------

// Each answers one of two static tables according to whether the word at +0x60
// is one. The test is `dec eax` followed by `jne`, so the second address is the
// one taken when the field equals one -- the branch that falls through, not the
// branch that jumps.
void* NFS_THISCALL TableFor_5ce250(void* self) {
    const unsigned address = At<unsigned>(self, 0x60) == 1u
        ? math::CurveBasisAddress(math::CurveBasis::Interpolating)
        : math::CurveBasisAddress(math::CurveBasis::Bezier);
    return reinterpret_cast<void*>(address);
}

void* NFS_THISCALL TableFor_5ce270(void* self) {
    const unsigned address = At<unsigned>(self, 0x60) == 1u
        ? math::CurveBasisAddress(math::CurveBasis::InterpolatingSecondDerivative)
        : math::CurveBasisAddress(math::CurveBasis::BezierSecondDerivative);
    return reinterpret_cast<void*>(address);
}

void* NFS_THISCALL TableFor_5ce290(void* self) {
    const unsigned address = At<unsigned>(self, 0x60) == 1u
        ? math::CurveBasisAddress(math::CurveBasis::InterpolatingDerivative)
        : math::CurveBasisAddress(math::CurveBasis::BezierDerivative);
    return reinterpret_cast<void*>(address);
}

}  // namespace nfs::expr

NFS_BIND_CODE(0x005ccc00, nfs::expr::HashOrZeroSeeded_5ccc00);
NFS_DIAGNOSTIC_CODE(0x005ccc00, nfs::expr::HashOrZeroSeeded_5ccc00);
NFS_BIND_CODE(0x005ccd60, nfs::expr::Sin_5ccd60);
NFS_DIAGNOSTIC_CODE(0x005ccd60, nfs::expr::Sin_5ccd60);
NFS_BIND_CODE(0x005ccd70, nfs::expr::Cos_5ccd70);
NFS_DIAGNOSTIC_CODE(0x005ccd70, nfs::expr::Cos_5ccd70);
NFS_BIND_CODE(0x005ccd80, nfs::expr::Tan_5ccd80);
NFS_DIAGNOSTIC_CODE(0x005ccd80, nfs::expr::Tan_5ccd80);
NFS_BIND_CODE(0x005ccde0, nfs::expr::Atan_5ccde0);
NFS_DIAGNOSTIC_CODE(0x005ccde0, nfs::expr::Atan_5ccde0);
NFS_BIND_CODE(0x005cce00, nfs::expr::Atan2_5cce00);
NFS_DIAGNOSTIC_CODE(0x005cce00, nfs::expr::Atan2_5cce00);
NFS_BIND_CODE(0x005cce80, nfs::expr::Exp_5cce80);
NFS_DIAGNOSTIC_CODE(0x005cce80, nfs::expr::Exp_5cce80);
NFS_BIND_CODE(0x005cceb0, nfs::expr::Log_5cceb0);
NFS_DIAGNOSTIC_CODE(0x005cceb0, nfs::expr::Log_5cceb0);
NFS_BIND_CODE(0x005cced0, nfs::expr::Log10_5cced0);
NFS_DIAGNOSTIC_CODE(0x005cced0, nfs::expr::Log10_5cced0);
NFS_BIND_CODE(0x005ccf30, nfs::expr::Sqrt_5ccf30);
NFS_DIAGNOSTIC_CODE(0x005ccf30, nfs::expr::Sqrt_5ccf30);
NFS_BIND_CODE(0x005ccf40, nfs::expr::Ceil_5ccf40);
NFS_DIAGNOSTIC_CODE(0x005ccf40, nfs::expr::Ceil_5ccf40);
NFS_BIND_CODE(0x005ccf60, nfs::expr::Abs_5ccf60);
NFS_DIAGNOSTIC_CODE(0x005ccf60, nfs::expr::Abs_5ccf60);
NFS_BIND_CODE(0x005ccf70, nfs::expr::Floor_5ccf70);
NFS_DIAGNOSTIC_CODE(0x005ccf70, nfs::expr::Floor_5ccf70);
NFS_BIND_CODE(0x005ccf90, nfs::expr::Round_5ccf90);
NFS_DIAGNOSTIC_CODE(0x005ccf90, nfs::expr::Round_5ccf90);
NFS_BIND_CODE(0x005cd020, nfs::expr::LogicalAnd_5cd020);
NFS_DIAGNOSTIC_CODE(0x005cd020, nfs::expr::LogicalAnd_5cd020);
NFS_BIND_CODE(0x005cd070, nfs::expr::LogicalOr_5cd070);
NFS_DIAGNOSTIC_CODE(0x005cd070, nfs::expr::LogicalOr_5cd070);
NFS_BIND_CODE(0x005cd0c0, nfs::expr::LowBitMask_5cd0c0);
NFS_DIAGNOSTIC_CODE(0x005cd0c0, nfs::expr::LowBitMask_5cd0c0);
NFS_BIND_CODE(0x005cd0d0, nfs::expr::LeftCount_5cd0d0);
NFS_DIAGNOSTIC_CODE(0x005cd0d0, nfs::expr::LeftCount_5cd0d0);
NFS_BIND_CODE(0x005cd130, nfs::expr::FillBalanced_5cd130);
NFS_DIAGNOSTIC_CODE(0x005cd130, nfs::expr::FillBalanced_5cd130);
NFS_BIND_CODE(0x005cd1a0, nfs::expr::FillBalancedRoot_5cd1a0);
NFS_DIAGNOSTIC_CODE(0x005cd1a0, nfs::expr::FillBalancedRoot_5cd1a0);
NFS_BIND_CODE(0x005cd1f0, nfs::expr::ReleaseRef_5cd1f0);
NFS_DIAGNOSTIC_CODE(0x005cd1f0, nfs::expr::ReleaseRef_5cd1f0);
NFS_BIND_CODE(0x005cd200, nfs::expr::Allocate_5cd200);
NFS_DIAGNOSTIC_CODE(0x005cd200, nfs::expr::Allocate_5cd200);
NFS_BIND_CODE(0x005cd220, nfs::expr::Remaining_5cd220);
NFS_DIAGNOSTIC_CODE(0x005cd220, nfs::expr::Remaining_5cd220);
NFS_BIND_CODE(0x005cd250, nfs::expr::CopyRetain_5cd250);
NFS_DIAGNOSTIC_CODE(0x005cd250, nfs::expr::CopyRetain_5cd250);
NFS_BIND_CODE(0x005cd260, nfs::expr::Allocate_5cd260);
NFS_DIAGNOSTIC_CODE(0x005cd260, nfs::expr::Allocate_5cd260);
NFS_BIND_CODE(0x005cd280, nfs::expr::Remaining_5cd280);
NFS_DIAGNOSTIC_CODE(0x005cd280, nfs::expr::Remaining_5cd280);
NFS_BIND_CODE(0x005cd2d0, nfs::expr::ProbeSlot_5cd2d0);
NFS_DIAGNOSTIC_CODE(0x005cd2d0, nfs::expr::ProbeSlot_5cd2d0);
NFS_BIND_CODE(0x005cd320, nfs::expr::FindByKey_5cd320);
NFS_DIAGNOSTIC_CODE(0x005cd320, nfs::expr::FindByKey_5cd320);
NFS_BIND_CODE(0x005cd370, nfs::expr::FindByPair_5cd370);
NFS_DIAGNOSTIC_CODE(0x005cd370, nfs::expr::FindByPair_5cd370);
NFS_BIND_CODE(0x005cd3d0, nfs::expr::InsertAll_5cd3d0);
NFS_DIAGNOSTIC_CODE(0x005cd3d0, nfs::expr::InsertAll_5cd3d0);
NFS_BIND_CODE(0x005cd8c0, nfs::expr::Construct_5cd8c0);
NFS_DIAGNOSTIC_CODE(0x005cd8c0, nfs::expr::Construct_5cd8c0);
NFS_BIND_CODE(0x005cd910, nfs::expr::ReverseBits_5cd910);
NFS_DIAGNOSTIC_CODE(0x005cd910, nfs::expr::ReverseBits_5cd910);
NFS_BIND_CODE(0x005cd940, nfs::expr::ReverseBits_5cd940);
NFS_DIAGNOSTIC_CODE(0x005cd940, nfs::expr::ReverseBits_5cd940);
NFS_BIND_CODE(0x005cd970, nfs::expr::ReverseBytes_5cd970);
NFS_DIAGNOSTIC_CODE(0x005cd970, nfs::expr::ReverseBytes_5cd970);
NFS_BIND_CODE(0x005ce250, nfs::expr::TableFor_5ce250);
NFS_DIAGNOSTIC_CODE(0x005ce250, nfs::expr::TableFor_5ce250);
NFS_BIND_CODE(0x005ce270, nfs::expr::TableFor_5ce270);
NFS_DIAGNOSTIC_CODE(0x005ce270, nfs::expr::TableFor_5ce270);
NFS_BIND_CODE(0x005ce290, nfs::expr::TableFor_5ce290);
NFS_DIAGNOSTIC_CODE(0x005ce290, nfs::expr::TableFor_5ce290);

// Left where they are, and why
//
// 0x005CCDA0 asin, 0x005CCDC0 acos, 0x005CCE20 sinh, 0x005CCE40 cosh,
//   0x005CCE60 tanh, 0x005CCEF0 mod, 0x005CCF10 pow -- each hands its argument
//   to a CRT helper in st(0), and the two-argument ones in st(0) and st(1).
//   0x007C44E0 opens with `fst QWORD PTR [esp]`, keeping what it was given on
//   the x87 stack; 0x007C99B8 and its two neighbours put a table address in edx
//   and jump; 0x007C45F0 and 0x007C9B0A read both slots. No declaration
//   expresses an argument arriving in an x87 register, and the ceil/floor way
//   out is closed: those two do take their double on the stack, these do not.
//
// 0x005CDD50 -- reached through OriginalAt from src/game/dead/legacy/signedwordat.cpp,
//   which replaces 0x005D16B0 with ForwardTwo<0x5CDD50u>. Replacing it would
//   turn that call back on ourselves instead of into the original, which is
//   what `make abi` looks for.

// Copies `make twins` found: byte for byte the same body at another address,
// with every relative operand still landing inside it. MSVC 7.1 instantiated
// each of these once per translation unit and the linker folded none of them.
NFS_BIND_CODE(0x00703360, nfs::expr::Construct_5cd8c0);
NFS_DIAGNOSTIC_CODE(0x00703360, nfs::expr::Construct_5cd8c0);
