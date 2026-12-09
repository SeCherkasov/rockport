#if defined(__i386__)
#include "game/audio/codec/word_block_transform.h"
#include "core/hook.h"

#include <cstddef>
#include <xmmintrin.h>

namespace nfs::audio {
namespace {
using RawWord = unsigned __attribute__((may_alias));
using Sample = float __attribute__((may_alias));
using SignedHalf = short __attribute__((may_alias));

constexpr unsigned kLastPredictor = 0;
constexpr unsigned kPreviousPredictor = 4;
constexpr unsigned kQuantizedSamples = 8;
constexpr unsigned kRowWidth = 16;
constexpr unsigned kRowCount = 16;

// The whole predictor nibble is significant. Indices 4..15 can reach
// the following predictor window and quantized samples in the same image.
struct WordBlockTables {
    float values[kQuantizedSamples + kRowCount * kRowWidth];
    unsigned char tail[8];
};
static_assert(sizeof(float) == 4);
static_assert(offsetof(WordBlockTables, tail) == 0x420);
static_assert(sizeof(WordBlockTables) == 0x428);

constexpr WordBlockTables MakeWordBlockTables() {
    WordBlockTables tables{{0.0f, 0.9375f, 1.796875f, 1.53125f,
                           0.0f, 0.0f, -0.8125f, -0.859375f}, {}};
    for (unsigned row = 0; row <= 12; ++row) {
        const int scale = 1 << (12u - row);
        for (unsigned nibble = 0; nibble < kRowWidth; ++nibble) {
            const int sample = static_cast<int>(nibble) - (nibble >= 8 ? 16 : 0);
            tables.values[kQuantizedSamples + row * kRowWidth + nibble] =
                static_cast<float>(sample * scale);
        }
    }
    return tables;
}

constinit volatile WordBlockTables wordBlockTables = MakeWordBlockTables();

const volatile WordBlockTables& Tables() {
    return wordBlockTables;
}

unsigned PredictorAddress(unsigned base, unsigned nibble) {
    return reinterpret_cast<unsigned>(&Tables().values[base + nibble]);
}

unsigned SampleRowAddress(unsigned row) {
    return reinterpret_cast<unsigned>(&Tables().values[kQuantizedSamples + row * kRowWidth]);
}

volatile RawWord& WordAt(unsigned address) {
    return *reinterpret_cast<volatile RawWord*>(address);
}
volatile Sample& SampleAt(unsigned address) {
    return *reinterpret_cast<volatile Sample*>(address);
}
unsigned char ByteAt(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
volatile WordBlockTransform& State(void* request) {
    return *static_cast<volatile WordBlockTransform*>(request);
}

// Native assembles each signed big-endian halfword in the top half of its
// actual pointer formal. The reader itself is held separately throughout.
int ReadHistoryValue(volatile unsigned* incoming, unsigned cursor) {
    auto* const bytes = reinterpret_cast<volatile unsigned char*>(incoming);
    bytes[2] = ByteAt(cursor + 1u);
    bytes[3] = ByteAt(cursor);
    return *reinterpret_cast<const volatile SignedHalf*>(bytes + 2);
}

__attribute__((target("sse"), always_inline)) inline __m128 LoadSingle(unsigned address) {
    __m128 value = _mm_load_ss(reinterpret_cast<const float*>(address));
    // Keep this scalar load fresh across possibly aliased sample publications.
    asm volatile("" : "+x"(value) : : "memory");
    return value;
}
__attribute__((target("sse"), always_inline)) inline void StoreSingle(
    unsigned address, __m128 value) {
    _mm_store_ss(reinterpret_cast<float*>(address), value);
    asm volatile("" : : : "memory");
}
} // namespace

__attribute__((noipa)) void WordBlockTransform::ReadLiteralIncoming(
    volatile unsigned* incoming) {
    auto& state = State(reinterpret_cast<void*>(incoming[0]));
    unsigned cursor = state.source;
    if (ByteAt(cursor) != 0xeeu) return;
    state.source = ++cursor;
    const int last = ReadHistoryValue(incoming, cursor);
    cursor += 2u;
    state.source = cursor;
    state.last = __builtin_bit_cast(unsigned, static_cast<float>(last));
    const int previous = ReadHistoryValue(incoming, cursor);
    cursor += 2u;
    state.source = cursor;
    state.previous = __builtin_bit_cast(unsigned, static_cast<float>(previous));

    auto* const bytes = reinterpret_cast<volatile unsigned char*>(incoming);
    for (unsigned left = 28; left != 0; --left) {
        const unsigned source = state.source;
        const unsigned char low = ByteAt(source + 1u);
        const unsigned char high = ByteAt(source);
        bytes[3] = high;
        bytes[2] = low;
        const int value = *reinterpret_cast<const volatile SignedHalf*>(bytes + 2);
        const unsigned output = state.output;
        SampleAt(output) = static_cast<float>(value);
        state.output = state.output + 4u;
        state.source = state.source + 2u;
    }
}

void WordBlockTransform::SeedOutput(unsigned& cursor, unsigned& destination) {
    auto& state = *static_cast<volatile WordBlockTransform*>(this);
    destination = state.output;
    const unsigned last = state.last;
    const unsigned previous = state.previous;
    WordAt(destination - 4u) = last;
    WordAt(destination - 8u) = previous;
    cursor = state.source;
}

void WordBlockTransform::DecodeWideBlock(unsigned& cursor, unsigned& destination) {
    auto& state = *static_cast<volatile WordBlockTransform*>(this);
    const unsigned predictor = ByteAt(cursor) >> 4;
    const long double k1 = SampleAt(PredictorAddress(kPreviousPredictor, predictor));
    const long double k0 = SampleAt(PredictorAddress(kLastPredictor, predictor));
    const unsigned row = SampleRowAddress(ByteAt(cursor) & 15u);
    unsigned high = ByteAt(cursor + 1u) >> 4;
    const unsigned nextCursor = cursor + 15u;
    const unsigned nextOutput = destination + 0x70u;
    for (unsigned index = 0; index != 14; ++index) {
        const unsigned slot = destination + (index << 3);
        const long double last = SampleAt(slot - 4u);
        const long double previous = SampleAt(slot - 8u);
        const long double value = SampleAt(row + (high << 2));
        const long double early = last * k0 + value;
        const long double first = previous * k1 + early;
        // Native reads the low nibble before publishing the first sample.
        const unsigned low = ByteAt(cursor + 1u + index) & 15u;
        SampleAt(slot) = static_cast<float>(first);
        const long double rounded = SampleAt(slot);
        const long double prior = SampleAt(slot - 4u);
        const long double nextValue = SampleAt(row + (low << 2));
        const long double late = rounded * k0 + nextValue;
        const long double second = prior * k1 + late;
        // Even the last pair reads the next header byte before its store.
        high = ByteAt(cursor + 2u + index) >> 4;
        SampleAt(slot + 4u) = static_cast<float>(second);
    }
    cursor = nextCursor;
    destination = nextOutput;
    state.last = WordAt(destination - 4u);
    state.previous = WordAt(destination - 8u);
    state.output = destination;
    state.source = cursor;
}

__attribute__((noipa)) void WordBlockTransform::DecodeWideIncoming(
    volatile unsigned* incoming) {
    auto* self = reinterpret_cast<WordBlockTransform*>(incoming[0]);
    unsigned cursor, destination;
    self->SeedOutput(cursor, destination);
    for (;;) {
        auto& state = *static_cast<volatile WordBlockTransform*>(self);
        if (Signed(state.remaining) <= 0) return;
        state.remaining = state.remaining - 28u;
        if (ByteAt(cursor) == 0xeeu) {
            ReadLiteral(self);
            self = reinterpret_cast<WordBlockTransform*>(incoming[0]);
            self->SeedOutput(cursor, destination);
        } else {
            self->DecodeWideBlock(cursor, destination);
        }
    }
}

__attribute__((target("sse"))) void WordBlockTransform::DecodeSingle(void* request) {
    auto& state = State(request);
    unsigned cursor = state.source;
    unsigned destination = state.output;
    __m128 last = LoadSingle(reinterpret_cast<unsigned>(&state.last));
    __m128 previous = LoadSingle(reinterpret_cast<unsigned>(&state.previous));
    while (Signed(state.remaining) > 0) {
        state.remaining = state.remaining - 28u;
        if (ByteAt(cursor) == 0xeeu) {
            ReadLiteral(request);
            last = LoadSingle(reinterpret_cast<unsigned>(&state.last));
            previous = LoadSingle(reinterpret_cast<unsigned>(&state.previous));
            cursor = state.source;
            destination = state.output;
            continue;
        }
        const unsigned predictor = ByteAt(cursor) >> 4;
        const unsigned row = SampleRowAddress(ByteAt(cursor) & 15u);
        for (unsigned index = 0; index != 14; ++index) {
            __m128 first = _mm_mul_ss(last, LoadSingle(PredictorAddress(kLastPredictor, predictor)));
            const unsigned high = ByteAt(cursor + 1u + index) >> 4;
            const __m128 prior =
                _mm_mul_ss(previous, LoadSingle(PredictorAddress(kPreviousPredictor, predictor)));
            first = _mm_add_ss(first, LoadSingle(row + (high << 2)));
            const __m128 lastTerm =
                _mm_mul_ss(last, LoadSingle(PredictorAddress(kPreviousPredictor, predictor)));
            first = _mm_add_ss(first, prior);
            const unsigned slot = destination + (index << 3);
            StoreSingle(slot, first);
            const unsigned low = ByteAt(cursor + 1u + index) & 15u;
            __m128 second = _mm_mul_ss(first, LoadSingle(PredictorAddress(kLastPredictor, predictor)));
            second = _mm_add_ss(second, LoadSingle(row + (low << 2)));
            second = _mm_add_ss(second, lastTerm);
            StoreSingle(slot + 4u, second);
            previous = first;
            last = second;
        }
        destination += 0x70u;
        cursor += 15u;
        StoreSingle(reinterpret_cast<unsigned>(&state.last), last);
        StoreSingle(reinterpret_cast<unsigned>(&state.previous), previous);
        state.output = destination;
        state.source = cursor;
    }
}

void __attribute__((naked, noipa)) WordBlockTransform::ReadLiteral(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ReadLiteralIncoming));
}

void __attribute__((naked, noipa)) WordBlockTransform::DecodeWide(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&DecodeWideIncoming));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00828c6b, nfs::audio::WordBlockTransform::ReadLiteral);
NFS_DIAGNOSTIC_CODE(0x00828c6b, nfs::audio::WordBlockTransform::ReadLiteral);
NFS_BIND_CODE(0x00828ce9, nfs::audio::WordBlockTransform::DecodeSingle);
NFS_DIAGNOSTIC_CODE(0x00828ce9, nfs::audio::WordBlockTransform::DecodeSingle);
NFS_BIND_CODE(0x00828dde, nfs::audio::WordBlockTransform::DecodeWide);
NFS_DIAGNOSTIC_CODE(0x00828dde, nfs::audio::WordBlockTransform::DecodeWide);

#endif
