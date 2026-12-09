#if !defined(__x86_64__)
#include "game/audio/mixer/linear_sample_resampler.h"

#include <cstddef>
#include <xmmintrin.h>
#include "core/hook.h"

namespace nfs::audio {
namespace {
// Shared lane staging for the vector path. Keep the native byte offsets
// and vector alignment, including all packed phase pairs.
struct alignas(16) LinearVectorScratch {
    unsigned left[8];
    unsigned right[4];
    unsigned phase[8];
};
static_assert(sizeof(unsigned) == 4 && sizeof(LinearVectorScratch) == 0x50);
static_assert(offsetof(LinearVectorScratch, left) == 0x0);
static_assert(offsetof(LinearVectorScratch, right) == 0x20);
static_assert(offsetof(LinearVectorScratch, phase) == 0x30);

struct alignas(16) LinearResamplerData {
    unsigned scalarFraction[2];
    float scalarScale;
    unsigned reserved;
    float vectorScale[4];
    LinearVectorScratch scratch;
};
static_assert(sizeof(float) == 4 && alignof(LinearResamplerData) == 16);
static_assert(sizeof(LinearResamplerData) == 0x70);
static_assert(offsetof(LinearResamplerData, scalarFraction) == 0);
static_assert(offsetof(LinearResamplerData, scalarScale) == 0x8);
static_assert(offsetof(LinearResamplerData, reserved) == 0xc);
static_assert(offsetof(LinearResamplerData, vectorScale) == 0x10);
static_assert(offsetof(LinearResamplerData, scratch) == 0x20);

constexpr float kVectorScale = 0x1p-31f;
constinit LinearResamplerData linearResamplerData{
    {}, 0x1p-32f, 0,
    {kVectorScale, kVectorScale, kVectorScale, kVectorScale}, {}
};

LinearResamplerData& ResamplerData() {
    return linearResamplerData;
}

unsigned StorageAddress(const void* cell) {
    return reinterpret_cast<unsigned>(cell);
}

unsigned ScalarFractionAddress() {
    return StorageAddress(ResamplerData().scalarFraction);
}

using Word = unsigned __attribute__((may_alias));
using Sample = float __attribute__((may_alias));
using Pair = long long __attribute__((may_alias));
using Vector4 = float __attribute__((vector_size(16), may_alias));
using Vector2 = __m64 __attribute__((may_alias));

unsigned ReadWord(unsigned address) {
    return *reinterpret_cast<volatile const Word*>(address);
}
void WriteWord(unsigned address, unsigned value) {
    *reinterpret_cast<volatile Word*>(address) = value;
}
long double ReadSample(unsigned address) {
    return *reinterpret_cast<volatile const Sample*>(address);
}
void WriteSample(unsigned address, long double value) {
    *reinterpret_cast<volatile Sample*>(address) = static_cast<float>(value);
}
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
unsigned SampleAddress(unsigned source, unsigned index, unsigned next = 0) {
    return source + (index + next) * 4u;
}

struct Step {
    unsigned whole;
    unsigned fraction;
};
struct Cursor {
    unsigned index;
    unsigned fraction;

    void Advance(Step step) {
        const unsigned long long sum =
            static_cast<unsigned long long>(fraction) + step.fraction;
        fraction = static_cast<unsigned>(sum);
        index += step.whole + static_cast<unsigned>(sum >> 32);
    }
    void AdvanceHalved(Step step) {
        // Vector interpolation uses the high 31 fraction bits. Its discarded
        // low bit must not participate in the following carry.
        fraction <<= 1;
        Advance(step);
    }
};

struct SampleRun {
    unsigned remaining;
    unsigned source;
    unsigned destination;
    Cursor cursor;
    Step step;
};

SampleRun Begin(volatile unsigned* input, bool publishFraction) {
    SampleRun run;
    run.remaining = input[0];
    run.source = input[1];
    run.destination = input[2];
    const unsigned fractionAddress = input[4];
    run.step.whole = input[5];
    run.cursor.fraction = ReadWord(fractionAddress);
    run.step.fraction = input[6];
    if (publishFraction) WriteWord(ScalarFractionAddress(), run.cursor.fraction);
    // In the scalar entry the publication can alias the original index word
    // or the index-pointer formal, so both reads belong after it.
    run.cursor.index = ReadWord(input[3]);
    return run;
}
void Finish(volatile unsigned* input, Cursor cursor) {
    // Reload both original pointer formals before either output publication.
    const unsigned fractionAddress = input[4];
    const unsigned indexAddress = input[3];
    WriteWord(fractionAddress, cursor.fraction);
    WriteWord(indexAddress, cursor.index);
}

void InterpolateWide(SampleRun& run) {
    const unsigned sample = SampleAddress(run.source, run.cursor.index);
    const long double right = ReadSample(sample + 4u);
    const long double left = ReadSample(sample);
    const long double slope = right - left;
    // The high half of this shared signed pair is deliberately not replaced.
    const long double fraction =
        *reinterpret_cast<volatile const Pair*>(ScalarFractionAddress());
    const long double weighted = (slope * fraction) *
        ReadSample(StorageAddress(&ResamplerData().scalarScale));
    const long double freshLeft = ReadSample(sample);
    const long double value = weighted + freshLeft;
    run.cursor.Advance(run.step);
    WriteWord(ScalarFractionAddress(), run.cursor.fraction);
    WriteSample(run.destination, value);
    run.destination += 4u;
}

__attribute__((always_inline, target("mmx,sse")))
inline __m128 LoadVector(unsigned address) {
    return *reinterpret_cast<volatile const Vector4*>(address);
}
__attribute__((always_inline, target("mmx,sse")))
inline void StoreVector(unsigned address, __m128 value) {
    *reinterpret_cast<volatile Vector4*>(address) = value;
}
__attribute__((always_inline, target("mmx,sse")))
inline __m128 LoadScalar(unsigned address) {
    return _mm_set_ss(*reinterpret_cast<volatile const Sample*>(address));
}

// Staging writes remain observable when source or output overlaps them.
// Hold the right sample before publishing this fraction, then read the left
// sample after publishing the right word, as in each native lane.
void StageLane(SampleRun& run, unsigned lane) {
    auto& scratch = ResamplerData().scratch;
    run.cursor.fraction >>= 1;
    const unsigned right = ReadWord(SampleAddress(run.source, run.cursor.index, 1));
    WriteWord(StorageAddress(scratch.phase) + lane * 4u, run.cursor.fraction);
    WriteWord(StorageAddress(scratch.right) + (lane & 3u) * 4u, right);
    const unsigned left = ReadWord(SampleAddress(run.source, run.cursor.index));
    run.cursor.AdvanceHalved(run.step);
    WriteWord(StorageAddress(scratch.left) + lane * 4u, left);
}

__attribute__((target("mmx,sse")))
void InterpolateEight(SampleRun& run, __m128 scale) {
    auto& scratch = ResamplerData().scratch;
    for (unsigned lane = 0; lane != 4; ++lane) StageLane(run, lane);
    const __m128 rightLow = LoadVector(StorageAddress(scratch.right));
    for (unsigned lane = 4; lane != 8; ++lane) StageLane(run, lane);
    const __m128 rightHigh = LoadVector(StorageAddress(scratch.right));
    __m128 low = _mm_cvtpi32_ps(scale,
        *reinterpret_cast<volatile const Vector2*>(StorageAddress(scratch.phase + 2)));
    __m128 high = _mm_cvtpi32_ps(scale,
        *reinterpret_cast<volatile const Vector2*>(StorageAddress(scratch.phase + 6)));
    low = _mm_shuffle_ps(low, low, 0x40);
    high = _mm_shuffle_ps(high, high, 0x40);
    low = _mm_cvtpi32_ps(low,
        *reinterpret_cast<volatile const Vector2*>(StorageAddress(scratch.phase)));
    high = _mm_cvtpi32_ps(high,
        *reinterpret_cast<volatile const Vector2*>(StorageAddress(scratch.phase + 4)));
    low = _mm_mul_ps(low, scale);
    high = _mm_mul_ps(high, scale);
    const __m128 leftLow = LoadVector(StorageAddress(scratch.left));
    const __m128 leftHigh = LoadVector(StorageAddress(scratch.left + 4));
    __m128 first = _mm_sub_ps(rightLow, leftLow);
    __m128 second = _mm_sub_ps(rightHigh, leftHigh);
    first = _mm_mul_ps(first, low);
    second = _mm_mul_ps(second, high);
    first = _mm_add_ps(first, LoadVector(StorageAddress(scratch.left)));
    second = _mm_add_ps(second, LoadVector(StorageAddress(scratch.left + 4)));
    StoreVector(run.destination, first);
    StoreVector(run.destination + 16u, second);
    run.destination += 32u;
}

__attribute__((target("mmx,sse")))
void InterpolateSingle(SampleRun& run, __m128 scale) {
    run.cursor.fraction >>= 1;
    __m128 right = LoadScalar(SampleAddress(run.source, run.cursor.index, 1));
    __m128 weight = _mm_cvtsi32_ss(scale, Signed(run.cursor.fraction));
    const __m128 left = LoadScalar(SampleAddress(run.source, run.cursor.index));
    right = _mm_sub_ss(right, left);
    weight = _mm_mul_ss(weight, scale);
    run.cursor.AdvanceHalved(run.step);
    right = _mm_mul_ss(right, weight);
    const __m128 value = _mm_add_ss(left, right);
    *reinterpret_cast<volatile Sample*>(run.destination) = _mm_cvtss_f32(value);
    run.destination += 4u;
}
} // namespace

__attribute__((noipa))
void LinearSampleResampler::ScalarIncoming(volatile unsigned* input) {
    SampleRun run = Begin(input, true);
    if (Signed(run.remaining) >= 2) {
        run.remaining -= 2u;
        do {
            InterpolateWide(run);
            InterpolateWide(run);
            run.remaining -= 2u;
        } while (Signed(run.remaining) >= 0);
        run.remaining += 2u;
    }
    while ((run.remaining & 1u) != 0) {
        InterpolateWide(run);
        --run.remaining;
    }
    Finish(input, run.cursor);
}

__attribute__((noipa, target("mmx,sse")))
void LinearSampleResampler::VectorIncoming(volatile unsigned* input) {
    SampleRun run = Begin(input, false);
    const __m128 scale = LoadVector(StorageAddress(ResamplerData().vectorScale));
    if (Signed(run.remaining) >= 8) {
        run.remaining -= 8u;
        do {
            InterpolateEight(run, scale);
            run.remaining -= 8u;
        } while (Signed(run.remaining) >= 0);
        run.remaining += 8u;
    }
    while ((run.remaining & 7u) != 0) {
        InterpolateSingle(run, scale);
        --run.remaining;
    }
    Finish(input, run.cursor);
}

// Native callers include a register-based resampler dispatch. Preserve all
// integer registers while borrowing the actual seven-word caller packet.
#define LINEAR_FRONT(name, implementation) \
__attribute__((naked)) void LinearSampleResampler::name( \
    int, const float*, float*, int*, unsigned*, int, unsigned) { \
    asm volatile("pushal\n\t.cfi_adjust_cfa_offset 32\n\t" \
        ".cfi_offset 7,-36\n\t.cfi_offset 6,-32\n\t.cfi_offset 5,-28\n\t" \
        ".cfi_offset 3,-20\n\t.cfi_offset 2,-16\n\t" \
        ".cfi_offset 1,-12\n\t.cfi_offset 0,-8\n\t" \
        "lea 36(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t" \
        "popal\n\t.cfi_adjust_cfa_offset -32\n\t" \
        ".cfi_restore 7\n\t.cfi_restore 6\n\t.cfi_restore 5\n\t" \
        ".cfi_restore 3\n\t.cfi_restore 2\n\t.cfi_restore 1\n\t.cfi_restore 0\n\tret" \
        : : "i"(&implementation)); \
}
LINEAR_FRONT(Scalar, ScalarIncoming)
LINEAR_FRONT(Vector, VectorIncoming)
#undef LINEAR_FRONT
} // namespace nfs::audio

NFS_BIND_CODE(0x00827790, nfs::audio::LinearSampleResampler::Scalar);
NFS_DIAGNOSTIC_CODE(0x00827790, nfs::audio::LinearSampleResampler::Scalar);
NFS_BIND_CODE(0x00827860, nfs::audio::LinearSampleResampler::Vector);
NFS_DIAGNOSTIC_CODE(0x00827860, nfs::audio::LinearSampleResampler::Vector);

#endif
