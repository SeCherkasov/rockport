#include "game/containers/packed_bit_fields.h"
#include "game/containers/packed_bit_field_reader.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/vectors/normalisethreeorcopy.h"
#include "core/preserve.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/shared/objects.h"

// Geometry, spline evaluation and binary record readers from zFoundation.
// The two-range group record owner lives in collections/ugroup.cpp.

namespace nfs::math {
float TableAngleScrubbed(float first, float second);
}  // namespace nfs::math

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A float the image carries. Read through its address so that the address is
// what ends up in the instruction, as it is in the original.
inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The one x87 instruction with no operator behind it.
inline float SquareRoot(float value) {
    float result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

// An angle in turns brought back into [0, 1). The original stores the angle
// before the test and again after, so the caller sees the raised value only
// when it was raised.
inline long double WrapTurn(long double turn, float zero, float one) {
    return turn < zero ? turn + one : turn;
}

// ---------------------------------------------------------------------------
// Two moves the original writes as instructions and not as calls.

// The same for the zero fills the pool does at init and at shutdown: three
// runs of sixty-four words each.
inline void ZeroWords(void* destination, unsigned count) {
    __asm__ volatile("rep stosl"
                     : "+D"(destination), "+c"(count)
                     : "a"(0u)
                     : "memory", "cc");
}

// ---------------------------------------------------------------------------
// The record readers.

// The four-byte reversal the readers open and close with. The original walks
// the two ends of the word towards each other; unrolled, it is two swaps.
inline void ReverseFour(void* word) {
    unsigned char* const bytes = static_cast<unsigned char*>(word);
    const unsigned char first = bytes[0];
    bytes[0] = bytes[3];
    bytes[3] = first;
    const unsigned char second = bytes[1];
    bytes[1] = bytes[2];
    bytes[2] = second;
}

// PackedBitFields and PackedBitFieldReader own the paired field transforms.
// Both take the record, a count
// of fields and that many width-and-shift pairs, all on the stack; the count
// is what makes the argument list vary, so the reference is variadic and the
// literal lists below land on the stack exactly as the original pushes them.

}  // namespace

// ---------------------------------------------------------------------------
// Spline evaluation.

// 0x005CE310. One coefficient out of the cubic 0x005CE2B0 builds: the whole
// four-word answer is put on the stack and the second word of it comes back.
float Evaluate_5ce310(void* source, float position) {
    using EvaluateFn = void(void*, float, void*);

    float result[4];
    ::nfs::CodeAt<EvaluateFn>(0x005ce2b0u)(source, position, result);
    return result[1];
}

// ---------------------------------------------------------------------------
// Geometry.

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using TableAngleScrubbedFn = decltype(::nfs::math::TableAngleScrubbed);

// 0x005CE6D0. Three angles out of a rotation matrix. The sine of the middle
// angle is the negated element at +0x18; the cosine of it is the square root
// of one less that squared, and when the cosine comes out exactly zero the
// matrix is degenerate and the first and third angles are read off a different
// pair of elements. Each angle is negated and, when it lands below zero,
// raised by one -- the angles are turns and not radians, which is why one is
// the whole circle here.
void EulerFromMatrix_5ce6d0(const float* matrix, float* first, float* second,
                            float* third) {
    const float zero = Constant(NFS_AT_INT(sharedFloatZero));
    const float one = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));

    const float sine = -matrix[6];
    const float cosine = SquareRoot(one - sine * sine);

    float front;
    float side;
    float up;
    float ahead;
    if (zero == cosine) {
        side = matrix[4];
        front = -matrix[5];
        up = zero;
        ahead = one;
    } else {
        const float scale = one / cosine;
        front = scale * matrix[7];
        side = scale * matrix[8];
        up = scale * matrix[3];
        ahead = scale * matrix[0];
    }

    *first = WrapTurn(-::nfs::Named<TableAngleScrubbedFn>(&::nfs::math::TableAngleScrubbed)(front, side),
                      zero, one);
    *second = WrapTurn(-::nfs::Named<TableAngleScrubbedFn>(&::nfs::math::TableAngleScrubbed)(sine, cosine),
                       zero, one);
    *third = WrapTurn(-::nfs::Named<TableAngleScrubbedFn>(&::nfs::math::TableAngleScrubbed)(up, ahead),
                      zero, one);
}

// 0x005CE800. The cross product of two three-component vectors, handed to the
// normaliser that answers with the unit vector or with the product itself.
float* Cross_5ce800([[maybe_unused]] const float* first,
                  [[maybe_unused]] const float* second,
                  [[maybe_unused]] float* result) {
    // Keep true incoming words, the two-slot graph and physical A/C/D relay.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0xc\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,DWORD PTR [esp+0x10]\n\t"
        "fld DWORD PTR [ecx+0x8]\n\t"
        "fmul DWORD PTR [eax+0x4]\n\t"
        "fld DWORD PTR [eax+0x8]\n\t"
        "fmul DWORD PTR [ecx+0x4]\n\t"
        "fsubp st(1),st\n\t"
        "fstp DWORD PTR [esp]\n\t"
        "fld DWORD PTR [eax+0x8]\n\t"
        "fmul DWORD PTR [ecx]\n\t"
        "fld DWORD PTR [ecx+0x8]\n\t"
        "fmul DWORD PTR [eax]\n\t"
        "fsubp st(1),st\n\t"
        "fstp DWORD PTR [esp+0x4]\n\t"
        "fld DWORD PTR [ecx+0x4]\n\t"
        "fmul DWORD PTR [eax]\n\t"
        "fld DWORD PTR [ecx]\n\t"
        "lea ecx,[esp]\n\t"
        "fmul DWORD PTR [eax+0x4]\n\t"
        "mov eax,DWORD PTR [esp+0x18]\n\t"
        "push eax\n\t"
        "push ecx\n\t"
        "fsubp st(1),st\n\t"
        "fstp DWORD PTR [esp+0x10]\n\t"
        "call " NFS_ASM_CODE(6055920) "\n\t"  // 0x5c67f0
        "add esp,0x14\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        : : : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                  "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// ---------------------------------------------------------------------------
// The record readers.

// 0x005CE990 and 0x005CEA10. Five fields, and then two words reversed.
template <unsigned Unpack>
void NFS_THISCALL ReadFive(void* self) {
    ReverseFour(self);
    if constexpr (Unpack == 0x005ce3c0u) {
        ::nfs::containers::PackedBitFields::ReverseFields(static_cast<unsigned char*>(self) + 4, 5u, 1u,
                                 0u, 1u, 1u, 1u, 2u, 5u, 3u, 0x18u, 8u);
    } else {
        ::nfs::containers::PackedBitFieldReader::ReadFields(static_cast<unsigned char*>(self) + 4, 5u, 1u,
                                 0u, 1u, 1u, 1u, 2u, 5u, 3u, 0x18u, 8u);
    }
    ReverseFour(static_cast<unsigned char*>(self) + 8);
    ReverseFour(static_cast<unsigned char*>(self) + 0xc);
}

// 0x005CEB10 and 0x005CEB90. The same with six.
template <unsigned Unpack>
void NFS_THISCALL ReadSix(void* self) {
    ReverseFour(self);
    if constexpr (Unpack == 0x005ce3c0u) {
        ::nfs::containers::PackedBitFields::ReverseFields(static_cast<unsigned char*>(self) + 4, 6u, 1u,
                                 0u, 1u, 1u, 1u, 2u, 1u, 3u, 1u, 4u, 0x1bu,
                                 5u);
    } else {
        ::nfs::containers::PackedBitFieldReader::ReadFields(static_cast<unsigned char*>(self) + 4, 6u, 1u,
                                 0u, 1u, 1u, 1u, 2u, 1u, 3u, 1u, 4u, 0x1bu,
                                 5u);
    }
    ReverseFour(static_cast<unsigned char*>(self) + 8);
    ReverseFour(static_cast<unsigned char*>(self) + 0xc);
}

// ---------------------------------------------------------------------------
// The small-block pool.




// ---------------------------------------------------------------------------


}  // namespace nfs::attrib

NFS_BIND_CODE(0x005ce310, nfs::attrib::Evaluate_5ce310);
NFS_DIAGNOSTIC_CODE(0x005ce310, nfs::attrib::Evaluate_5ce310);
NFS_BIND_CODE(0x005ce6d0, nfs::attrib::EulerFromMatrix_5ce6d0);
NFS_DIAGNOSTIC_CODE(0x005ce6d0, nfs::attrib::EulerFromMatrix_5ce6d0);
NFS_BIND_CODE(0x005ce800, nfs::attrib::Cross_5ce800);
NFS_DIAGNOSTIC_CODE(0x005ce800, nfs::attrib::Cross_5ce800);


NFS_BIND_CODE(0x005ce990, nfs::attrib::ReadFive<0x005ce3c0u>);
NFS_DIAGNOSTIC_CODE(0x005ce990, nfs::attrib::ReadFive<0x005ce3c0u>);
NFS_BIND_CODE(0x005cea10, nfs::attrib::ReadFive<0x005ce500u>);
NFS_DIAGNOSTIC_CODE(0x005cea10, nfs::attrib::ReadFive<0x005ce500u>);
NFS_BIND_CODE(0x005ceb10, nfs::attrib::ReadSix<0x005ce3c0u>);
NFS_DIAGNOSTIC_CODE(0x005ceb10, nfs::attrib::ReadSix<0x005ce3c0u>);
NFS_BIND_CODE(0x005ceb90, nfs::attrib::ReadSix<0x005ce500u>);
NFS_DIAGNOSTIC_CODE(0x005ceb90, nfs::attrib::ReadSix<0x005ce500u>);
