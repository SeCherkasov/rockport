#if !defined(__x86_64__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/audio/mixer/cubic_sample_resampler.h"

#include <cstddef>
#include <xmmintrin.h>
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
// Shared lane staging for the vector path. Keep the native byte offsets
// and vector alignment, including all packed phase pairs.
struct alignas(16) CubicVectorScratch {
    unsigned before[4];
    unsigned current[4];
    unsigned next[4];
    unsigned after[4];
    unsigned phase[4];
};
static_assert(sizeof(unsigned) == 4 && sizeof(CubicVectorScratch) == 0x50);
static_assert(offsetof(CubicVectorScratch, before) == 0x0);
static_assert(offsetof(CubicVectorScratch, current) == 0x10);
static_assert(offsetof(CubicVectorScratch, next) == 0x20);
static_assert(offsetof(CubicVectorScratch, after) == 0x30);
static_assert(offsetof(CubicVectorScratch, phase) == 0x40);

struct alignas(16) CubicVectorData {
    float phaseScale[4];
    CubicVectorScratch scratch;
    float half[4];
    float two[4];
    float three[4];
    float five[4];
    unsigned parkedStack;
    unsigned char reserved[12];
};
static_assert(offsetof(CubicVectorData, phaseScale) == 0);
static_assert(offsetof(CubicVectorData, scratch) == 0x10);
static_assert(offsetof(CubicVectorData, half) == 0x60);
static_assert(offsetof(CubicVectorData, two) == 0x70);
static_assert(offsetof(CubicVectorData, three) == 0x80);
static_assert(offsetof(CubicVectorData, five) == 0x90);
static_assert(offsetof(CubicVectorData, parkedStack) == 0xa0);
static_assert(sizeof(CubicVectorData) == 0xb0);

constexpr float kPhaseScale = 0x1p-31f;
constinit CubicVectorData cubicVectorData{
    {kPhaseScale, kPhaseScale, kPhaseScale, kPhaseScale}, {},
    {0.5f, 0.5f, 0.5f, 0.5f}, {2.0f, 2.0f, 2.0f, 2.0f},
    {3.0f, 3.0f, 3.0f, 3.0f}, {5.0f, 5.0f, 5.0f, 5.0f}, 0, {}
};

CubicVectorData& VectorData() {
    return cubicVectorData;
}

unsigned VectorAddress(const void* cell) {
    return reinterpret_cast<unsigned>(cell);
}

// The original scalar phase scale is slightly below 2^-16.
constexpr float kScalarPhaseScale = __builtin_bit_cast(float, 0x377ffc9cu);

using Word = unsigned __attribute__((may_alias));
using HalfWord = unsigned short __attribute__((may_alias));
using Sample = float __attribute__((may_alias));
using PairWords = long long __attribute__((may_alias));
using SampleQuad = float __attribute__((vector_size(16), may_alias));

unsigned ReadWord(unsigned address) {
    return *reinterpret_cast<volatile const Word*>(address);
}
void WriteWord(unsigned address, unsigned value) {
    *reinterpret_cast<volatile Word*>(address) = value;
}
void WriteHalfWord(unsigned address, unsigned short value) {
    *reinterpret_cast<volatile HalfWord*>(address) = value;
}
long double ReadSample(unsigned address) {
    return *reinterpret_cast<volatile const Sample*>(address);
}
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }

// Scalar coefficients stay wide, with fresh source loads for each polynomial
// term. In particular the native doubled P1 is one load followed by FADD ST0.
long double InterpolateWide(unsigned samples, long double t, long double half,
                            volatile unsigned* input, unsigned& sampleIndex) {
    const long double square = t * t;
    const long double p0 = ReadSample(samples);
    const long double p1 = ReadSample(samples + 4u);
    long double a = (p0 - p1) * ReadSample(NFS_AT(sharedFloat3));
    a = a - ReadSample(samples - 4u);
    a = a + ReadSample(samples + 8u);
    const long double cubic = (a * half) * (square * t);
    const long double next = ReadSample(samples + 4u);
    long double b = (next + next) + ReadSample(samples - 4u);
    const long double current = ReadSample(samples);
    const long double five = ReadSample(NFS_AT(earlySharedFloatFive));
    long double other = current * five;
    other = other + ReadSample(samples + 8u);
    // The formal is held before the final source reads and output write.
    sampleIndex = input[4];
    b = (b - other * half) * square;
    const long double sum = cubic + b;
    const long double after = ReadSample(samples + 4u);
    const long double before = ReadSample(samples - 4u);
    const long double linear = ((after - before) * half) * t;
    return (sum + linear) + ReadSample(samples);
}

struct VectorCursor {
    unsigned index;
    unsigned fraction;
    unsigned stepWhole;
    unsigned stepFraction;

    void Advance() {
        const unsigned long long sum =
            static_cast<unsigned long long>(fraction << 1) + stepFraction;
        fraction = static_cast<unsigned>(sum);
        index += stepWhole + static_cast<unsigned>(sum >> 32);
    }
    unsigned Address(unsigned source, unsigned offset = 0) const {
        return source + index * 4u + offset;
    }
};

__attribute__((always_inline, target("sse"))) inline
__m128 LoadQuad(unsigned address) {
    return *reinterpret_cast<volatile const SampleQuad*>(address);
}
__attribute__((always_inline, target("sse"))) inline
__m128 LoadScalar(unsigned address) {
    return _mm_set_ss(*reinterpret_cast<volatile const Sample*>(address));
}
__attribute__((always_inline, target("sse"))) inline
__m128 ConvertPair(unsigned address) {
    __m128 value = _mm_setzero_ps();
    // The memory form converts the pair without entering MMX state. Native
    // has no EMMS, and the caller resumes x87 work after the callback.
    asm volatile("cvtpi2ps %[pair],%[value]"
                 : [value] "+x"(value)
                 : [pair] "m"(*reinterpret_cast<volatile const PairWords*>(address)));
    return value;
}

template <bool scalar>
__attribute__((always_inline, target("sse"))) inline
__m128 Multiply(__m128 first, __m128 second) {
    return scalar ? _mm_mul_ss(first, second) : _mm_mul_ps(first, second);
}
template <bool scalar>
__attribute__((always_inline, target("sse"))) inline
__m128 Add(__m128 first, __m128 second) {
    return scalar ? _mm_add_ss(first, second) : _mm_add_ps(first, second);
}
template <bool scalar>
__attribute__((always_inline, target("sse"))) inline
__m128 Subtract(__m128 first, __m128 second) {
    return scalar ? _mm_sub_ss(first, second) : _mm_sub_ps(first, second);
}
template <bool scalar>
__attribute__((always_inline, target("sse"))) inline
__m128 Constant(unsigned address) {
    return scalar ? LoadScalar(address) : LoadQuad(address);
}

template <bool scalar>
__attribute__((target("sse")))
__m128 InterpolateVector(__m128 before, __m128 p0, __m128 p1, __m128 p2, __m128 t) {
    __m128 a = Subtract<scalar>(p0, p1);
    a = Multiply<scalar>(a, Constant<scalar>(VectorAddress(VectorData().three)));
    a = Subtract<scalar>(a, before);
    a = Add<scalar>(a, p2);
    a = Multiply<scalar>(a, Constant<scalar>(VectorAddress(VectorData().half)));
    __m128 b = Multiply<scalar>(Constant<scalar>(VectorAddress(VectorData().two)), p1);
    b = Add<scalar>(b, before);
    __m128 other = Multiply<scalar>(Constant<scalar>(VectorAddress(VectorData().five)), p0);
    other = Add<scalar>(other, p2);
    other = Multiply<scalar>(other, Constant<scalar>(VectorAddress(VectorData().half)));
    b = Subtract<scalar>(b, other);
    __m128 c = Subtract<scalar>(p1, before);
    c = Multiply<scalar>(c, Constant<scalar>(VectorAddress(VectorData().half)));
    c = Multiply<scalar>(c, t);
    t = Multiply<scalar>(t, t);
    b = Multiply<scalar>(b, t);
    // This vector polynomial really uses t^4; the scalar x87 mode uses t^3.
    t = Multiply<scalar>(t, t);
    a = Multiply<scalar>(a, t);
    c = Add<scalar>(c, b);
    return Add<scalar>(Add<scalar>(p0, a), c);
}

void StageLane(VectorCursor& cursor, unsigned source, unsigned lane) {
    cursor.fraction >>= 1;
    const unsigned before = ReadWord(cursor.Address(source, -4u));
    WriteWord(VectorAddress(VectorData().scratch.phase) + lane * 4u, cursor.fraction);
    WriteWord(VectorAddress(VectorData().scratch.before) + lane * 4u, before);
    const unsigned p0 = ReadWord(cursor.Address(source));
    WriteWord(VectorAddress(VectorData().scratch.current) + lane * 4u, p0);
    const unsigned p1 = ReadWord(cursor.Address(source, 4u));
    WriteWord(VectorAddress(VectorData().scratch.next) + lane * 4u, p1);
    const unsigned p2 = ReadWord(cursor.Address(source, 8u));
    WriteWord(VectorAddress(VectorData().scratch.after) + lane * 4u, p2);
    cursor.Advance();
}

__attribute__((target("sse")))
void ProcessFour(VectorCursor& cursor, unsigned source, unsigned destination) {
    for (unsigned lane = 0; lane != 4; ++lane) StageLane(cursor, source, lane);
    __m128 t = ConvertPair(VectorAddress(VectorData().scratch.phase + 2));
    const __m128 before = LoadQuad(VectorAddress(VectorData().scratch.before));
    t = _mm_shuffle_ps(t, t, 0x40);
    const __m128 p0 = LoadQuad(VectorAddress(VectorData().scratch.current));
    const __m128 low = ConvertPair(VectorAddress(VectorData().scratch.phase));
    t = _mm_shuffle_ps(low, t, 0xe4);
    const __m128 p1 = LoadQuad(VectorAddress(VectorData().scratch.next));
    const __m128 p2 = LoadQuad(VectorAddress(VectorData().scratch.after));
    t = _mm_mul_ps(t, LoadQuad(VectorAddress(VectorData().phaseScale)));
    const __m128 value = InterpolateVector<false>(before, p0, p1, p2, t);
    *reinterpret_cast<volatile SampleQuad*>(destination) = value;
}

__attribute__((target("sse")))
void ProcessOne(VectorCursor& cursor, unsigned source, unsigned destination) {
    cursor.fraction >>= 1;
    const __m128 before = LoadScalar(cursor.Address(source, -4u));
    WriteWord(VectorAddress(VectorData().scratch.phase), cursor.fraction);
    const __m128 p0 = LoadScalar(cursor.Address(source));
    const __m128 p1 = LoadScalar(cursor.Address(source, 4u));
    const __m128 p2 = LoadScalar(cursor.Address(source, 8u));
    cursor.Advance();
    __m128 t = ConvertPair(VectorAddress(VectorData().scratch.phase));
    t = _mm_mul_ps(t, LoadQuad(VectorAddress(VectorData().phaseScale)));
    const __m128 value = InterpolateVector<true>(before, p0, p1, p2, t);
    *reinterpret_cast<volatile Sample*>(destination) = _mm_cvtss_f32(value);
}
} // namespace

__attribute__((noipa))
void CubicSampleResampler::ScalarIncoming(volatile unsigned* input) {
    const unsigned phaseAddress = input[4];
    const unsigned high = *reinterpret_cast<volatile const HalfWord*>(phaseAddress + 2u);
    input[4] = 0;
    const unsigned whole = input[5];
    WriteWord(phaseAddress, high);
    const unsigned rate = (whole << 16) | (input[6] >> 16);
    if (Signed(input[0]) > 0) {
        const long double half = ReadSample(NFS_AT(sharedGeneralHalf));
        const unsigned source = input[1];
        const unsigned indexAddress = input[3];
        bool again;
        do {
            const unsigned raw = ReadWord(phaseAddress);
            long double t = static_cast<long double>(Signed(ReadWord(phaseAddress)));
            if (Signed(raw) < 0) t = t + ReadSample(NFS_AT(sharedUnsigned32WrapFloat));
            t = t * ReadSample(VectorAddress(&kScalarPhaseScale));
            const unsigned samples = source + ReadWord(indexAddress) * 4u;
            unsigned sampleIndex;
            const long double value = InterpolateWide(samples, t, half, input, sampleIndex);
            const unsigned destination = input[2];
            *reinterpret_cast<volatile Sample*>(destination + sampleIndex * 4u) =
                static_cast<float>(value);
            WriteWord(phaseAddress, ReadWord(phaseAddress) + rate);
            const unsigned advance = ReadWord(phaseAddress) >> 16;
            WriteWord(indexAddress, ReadWord(indexAddress) + advance);
            WriteHalfWord(phaseAddress + 2u, 0);
            ++sampleIndex;
            const unsigned bound = input[0];
            input[4] = sampleIndex;
            again = Signed(sampleIndex) < Signed(bound);
        } while (again);
    }
    WriteWord(phaseAddress, ReadWord(phaseAddress) << 16);
}

__attribute__((noipa, target("sse")))
void CubicSampleResampler::VectorIncoming(volatile unsigned* input, unsigned nativeParkAddress) {
    unsigned remaining = input[0];
    const unsigned source = input[1];
    unsigned destination = input[2];
    const unsigned phaseAddress = input[4];
    VectorCursor cursor;
    cursor.stepWhole = input[5];
    cursor.fraction = ReadWord(phaseAddress);
    cursor.stepFraction = input[6];
    cursor.index = ReadWord(input[3]);
    // Keep the native publication if a source/destination aliases this word.
    // Actual C++ execution retains a normal stack and unwindable frame.
    WriteWord(VectorAddress(&VectorData().parkedStack), nativeParkAddress);
    if (Signed(remaining) >= 4) {
        remaining -= 4u;
        do {
            ProcessFour(cursor, source, destination);
            destination += 16u;
            remaining -= 4u;
        } while (Signed(remaining) >= 0);
        remaining += 4u;
    }
    while ((remaining & 3u) != 0) {
        ProcessOne(cursor, source, destination);
        destination += 4u;
        --remaining;
    }
    const unsigned finalPhase = input[4];
    const unsigned finalIndex = input[3];
    WriteWord(finalPhase, cursor.fraction);
    WriteWord(finalIndex, cursor.index);
}

__attribute__((naked)) void CubicSampleResampler::Scalar(
    int, const float*, float*, int*, unsigned*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ScalarIncoming));
}

__attribute__((naked)) void CubicSampleResampler::Vector(
    int, const float*, float*, int*, unsigned*, unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpushal\n\t"
                 ".cfi_offset 7,-40\n\t.cfi_offset 6,-36\n\t"
                 ".cfi_offset 3,-24\n\t.cfi_offset 2,-20\n\t"
                 ".cfi_offset 1,-16\n\t.cfi_offset 0,-12\n\t"
                 "push %%ebp\n\tmov %%esp,%%eax\n\tpush %%eax\n\t"
                 "lea 8(%%ebp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "add $8,%%esp\n\tpop %%ebp\n\tpopal\n\t"
                 ".cfi_restore 7\n\t.cfi_restore 6\n\t.cfi_restore 3\n\t"
                 ".cfi_restore 2\n\t.cfi_restore 1\n\t.cfi_restore 0\n\t"
                 "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
                 : : "i"(&VectorIncoming));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0082741d, nfs::audio::CubicSampleResampler::Scalar);
NFS_DIAGNOSTIC_CODE(0x0082741d, nfs::audio::CubicSampleResampler::Scalar);
NFS_BIND_CODE(0x008274f0, nfs::audio::CubicSampleResampler::Vector);
NFS_DIAGNOSTIC_CODE(0x008274f0, nfs::audio::CubicSampleResampler::Vector);

#endif
