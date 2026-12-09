#if defined(__x86_64__)
#include "game/audio/codec/codec_decoder.h"
#include "game/math/calculation.h"
#endif
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/audio/codec/coefficient_stream.h"
#include "game/audio/codec/coefficient_tables.h"
#include "core/hook.h"
#if !defined(__x86_64__)
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#endif

#include <cstddef>

namespace nfs::audio::codec_detail {
constinit const CoefficientTables coefficientTables{
    {
        0x00000000u, 0x00000001u, 0x00000003u, 0x00000007u, 0x0000000fu,
        0x0000001fu, 0x0000003fu, 0x0000007fu, 0x000000ffu, 0x00000000u
    },
    {
        0.0f, -0.996776f, -0.990327f, -0.983879f, -0.977431f, -0.970982f,
        -0.964534f, -0.958085f, -0.951637f, -0.930754f, -0.90496f, -0.879167f,
        -0.853373f, -0.827579f, -0.801786f, -0.775992f,
        -0.750198f, -0.724405f, -0.698611f, -0.670635f, -0.619048f, -0.56746f,
        -0.515873f, -0.464286f, -0.412698f, -0.361111f, -0.309524f, -0.257937f,
        -0.206349f, -0.154762f, -0.103175f, -0.051587f, 0.0f, 0.051587f, 0.103175f,
        0.154762f, 0.206349f, 0.257937f, 0.309524f, 0.361111f, 0.412698f, 0.464286f,
        0.515873f, 0.56746f, 0.619048f, 0.670635f, 0.698611f, 0.724405f, 0.750198f,
        0.775992f, 0.801786f, 0.827579f, 0.853373f, 0.879167f, 0.90496f, 0.930754f,
        0.951637f, 0.958085f, 0.964534f, 0.970982f, 0.977431f, 0.983879f, 0.990327f,
        0.996776f
    }
};
} // namespace nfs::audio::codec_detail

namespace nfs::audio {
namespace {

struct __attribute__((may_alias)) BitWindow {
    unsigned cursor;
    unsigned window;
    unsigned heldBits;
    unsigned interleaved;
    unsigned coefficientThreshold;
    float levels[64];
    float parameters[12];
    float synthesisHistory[12];
    unsigned history[324];
};
static_assert(offsetof(BitWindow, levels) == 0x14);
static_assert(offsetof(BitWindow, parameters) == 0x114);
static_assert(offsetof(BitWindow, history) == 0x174);
static_assert(sizeof(BitWindow) == 0x684);

struct __attribute__((may_alias)) CoefficientToken {
    unsigned nextPage;
    unsigned bits;
    float value;
};
struct CoefficientCodebook {
    unsigned char prefix[2][256];
    CoefficientToken tokens[29];
    unsigned tail;
};
static_assert(sizeof(CoefficientToken) == 12);
static_assert(offsetof(CoefficientToken, bits) == 4);
static_assert(offsetof(CoefficientToken, value) == 8);
static_assert(offsetof(CoefficientCodebook, tokens) == 0x200);
static_assert(offsetof(CoefficientCodebook, tail) == 0x35c);
static_assert(sizeof(CoefficientCodebook) == 0x360);

// Keep the original mutable image and volatile reads across decoder stages.
constinit CoefficientCodebook coefficientCodebook = {
    {
        {
            0x04, 0x06, 0x05, 0x09, 0x04, 0x06, 0x05, 0x0d, 0x04, 0x06, 0x05, 0x0a, 0x04, 0x06, 0x05, 0x11,
            0x04, 0x06, 0x05, 0x09, 0x04, 0x06, 0x05, 0x0e, 0x04, 0x06, 0x05, 0x0a, 0x04, 0x06, 0x05, 0x15,
            0x04, 0x06, 0x05, 0x09, 0x04, 0x06, 0x05, 0x0d, 0x04, 0x06, 0x05, 0x0a, 0x04, 0x06, 0x05, 0x12,
            0x04, 0x06, 0x05, 0x09, 0x04, 0x06, 0x05, 0x0e, 0x04, 0x06, 0x05, 0x0a, 0x04, 0x06, 0x05, 0x19,
            0x04, 0x06, 0x05, 0x09, 0x04, 0x06, 0x05, 0x0d, 0x04, 0x06, 0x05, 0x0a, 0x04, 0x06, 0x05, 0x11,
            0x04, 0x06, 0x05, 0x09, 0x04, 0x06, 0x05, 0x0e, 0x04, 0x06, 0x05, 0x0a, 0x04, 0x06, 0x05, 0x16,
            0x04, 0x06, 0x05, 0x09, 0x04, 0x06, 0x05, 0x0d, 0x04, 0x06, 0x05, 0x0a, 0x04, 0x06, 0x05, 0x12,
            0x04, 0x06, 0x05, 0x09, 0x04, 0x06, 0x05, 0x0e, 0x04, 0x06, 0x05, 0x0a, 0x04, 0x06, 0x05, 0x00,
            0x04, 0x06, 0x05, 0x09, 0x04, 0x06, 0x05, 0x0d, 0x04, 0x06, 0x05, 0x0a, 0x04, 0x06, 0x05, 0x11,
            0x04, 0x06, 0x05, 0x09, 0x04, 0x06, 0x05, 0x0e, 0x04, 0x06, 0x05, 0x0a, 0x04, 0x06, 0x05, 0x15,
            0x04, 0x06, 0x05, 0x09, 0x04, 0x06, 0x05, 0x0d, 0x04, 0x06, 0x05, 0x0a, 0x04, 0x06, 0x05, 0x12,
            0x04, 0x06, 0x05, 0x09, 0x04, 0x06, 0x05, 0x0e, 0x04, 0x06, 0x05, 0x0a, 0x04, 0x06, 0x05, 0x1a,
            0x04, 0x06, 0x05, 0x09, 0x04, 0x06, 0x05, 0x0d, 0x04, 0x06, 0x05, 0x0a, 0x04, 0x06, 0x05, 0x11,
            0x04, 0x06, 0x05, 0x09, 0x04, 0x06, 0x05, 0x0e, 0x04, 0x06, 0x05, 0x0a, 0x04, 0x06, 0x05, 0x16,
            0x04, 0x06, 0x05, 0x09, 0x04, 0x06, 0x05, 0x0d, 0x04, 0x06, 0x05, 0x0a, 0x04, 0x06, 0x05, 0x12,
            0x04, 0x06, 0x05, 0x09, 0x04, 0x06, 0x05, 0x0e, 0x04, 0x06, 0x05, 0x0a, 0x04, 0x06, 0x05, 0x02,
        },
        {
            0x04, 0x0b, 0x07, 0x0f, 0x04, 0x0c, 0x08, 0x13, 0x04, 0x0b, 0x07, 0x10, 0x04, 0x0c, 0x08, 0x17,
            0x04, 0x0b, 0x07, 0x0f, 0x04, 0x0c, 0x08, 0x14, 0x04, 0x0b, 0x07, 0x10, 0x04, 0x0c, 0x08, 0x1b,
            0x04, 0x0b, 0x07, 0x0f, 0x04, 0x0c, 0x08, 0x13, 0x04, 0x0b, 0x07, 0x10, 0x04, 0x0c, 0x08, 0x18,
            0x04, 0x0b, 0x07, 0x0f, 0x04, 0x0c, 0x08, 0x14, 0x04, 0x0b, 0x07, 0x10, 0x04, 0x0c, 0x08, 0x01,
            0x04, 0x0b, 0x07, 0x0f, 0x04, 0x0c, 0x08, 0x13, 0x04, 0x0b, 0x07, 0x10, 0x04, 0x0c, 0x08, 0x17,
            0x04, 0x0b, 0x07, 0x0f, 0x04, 0x0c, 0x08, 0x14, 0x04, 0x0b, 0x07, 0x10, 0x04, 0x0c, 0x08, 0x1c,
            0x04, 0x0b, 0x07, 0x0f, 0x04, 0x0c, 0x08, 0x13, 0x04, 0x0b, 0x07, 0x10, 0x04, 0x0c, 0x08, 0x18,
            0x04, 0x0b, 0x07, 0x0f, 0x04, 0x0c, 0x08, 0x14, 0x04, 0x0b, 0x07, 0x10, 0x04, 0x0c, 0x08, 0x03,
            0x04, 0x0b, 0x07, 0x0f, 0x04, 0x0c, 0x08, 0x13, 0x04, 0x0b, 0x07, 0x10, 0x04, 0x0c, 0x08, 0x17,
            0x04, 0x0b, 0x07, 0x0f, 0x04, 0x0c, 0x08, 0x14, 0x04, 0x0b, 0x07, 0x10, 0x04, 0x0c, 0x08, 0x1b,
            0x04, 0x0b, 0x07, 0x0f, 0x04, 0x0c, 0x08, 0x13, 0x04, 0x0b, 0x07, 0x10, 0x04, 0x0c, 0x08, 0x18,
            0x04, 0x0b, 0x07, 0x0f, 0x04, 0x0c, 0x08, 0x14, 0x04, 0x0b, 0x07, 0x10, 0x04, 0x0c, 0x08, 0x01,
            0x04, 0x0b, 0x07, 0x0f, 0x04, 0x0c, 0x08, 0x13, 0x04, 0x0b, 0x07, 0x10, 0x04, 0x0c, 0x08, 0x17,
            0x04, 0x0b, 0x07, 0x0f, 0x04, 0x0c, 0x08, 0x14, 0x04, 0x0b, 0x07, 0x10, 0x04, 0x0c, 0x08, 0x1c,
            0x04, 0x0b, 0x07, 0x0f, 0x04, 0x0c, 0x08, 0x13, 0x04, 0x0b, 0x07, 0x10, 0x04, 0x0c, 0x08, 0x18,
            0x04, 0x0b, 0x07, 0x0f, 0x04, 0x0c, 0x08, 0x14, 0x04, 0x0b, 0x07, 0x10, 0x04, 0x0c, 0x08, 0x03,
        },
    },
    {
        {1, 8, 0.0f},
        {1, 7, 0.0f},
        {0, 8, 0.0f},
        {0, 7, 0.0f},
        {0, 2, 0.0f},
        {0, 2, -1.0f},
        {0, 2, 1.0f},
        {0, 3, -1.0f},
        {0, 3, 1.0f},
        {1, 4, -2.0f},
        {1, 4, 2.0f},
        {1, 3, -2.0f},
        {1, 3, 2.0f},
        {1, 5, -3.0f},
        {1, 5, 3.0f},
        {1, 4, -3.0f},
        {1, 4, 3.0f},
        {1, 6, -4.0f},
        {1, 6, 4.0f},
        {1, 5, -4.0f},
        {1, 5, 4.0f},
        {1, 7, -5.0f},
        {1, 7, 5.0f},
        {1, 6, -5.0f},
        {1, 6, 5.0f},
        {1, 8, -6.0f},
        {1, 8, 6.0f},
        {1, 7, -6.0f},
        {1, 7, 6.0f},
    },
    0
};

const volatile CoefficientCodebook& Codebook() {
    return coefficientCodebook;
}

#if defined(__x86_64__)
using nfs::math::WithPrecision;
CodecDecoder& NativeState(void* reader) { return *static_cast<CodecDecoder*>(reader); }
}
unsigned CodecCoefficientStream::Read(void* reader, unsigned count) {
    auto& s = NativeState(reader);
    const unsigned result = s.currentByte & codec_detail::Tables().masks[count];
    Drop(reader, count);
    return result;
}
void* CodecCoefficientStream::Drop(void* reader, unsigned count) {
    auto& s = NativeState(reader);
    s.currentByte >>= count & 31u;
    s.bitCount -= count;
    if (__builtin_bit_cast(int, s.bitCount) < 8) {
        s.currentByte |= unsigned(*s.byteCursor++) << (s.bitCount & 31u);
        s.bitCount += 8;
    }
    return reader;
}
unsigned CodecCoefficientStream::ReadEntry(unsigned count, void* reader) { return Read(reader, count); }
void CodecCoefficientStream::Decode(void* reader, int mode, float* output, int stride) {
    int position = 0;
    unsigned page = 0;
    do {
        float value;
        if (mode == 0) {
            const unsigned code = NativeState(reader).currentByte & 3u;
            value = code == 1 ? -2.0f : code == 3 ? 2.0f : 0.0f;
            Drop(reader, (code & 1u) ? 2 : 1);
        } else {
            const auto& book = Codebook();
            const unsigned code = book.prefix[page][NativeState(reader).currentByte & 255u];
            const auto& token = book.tokens[code];
            page = token.nextPage;
            Drop(reader, token.bits);
            if (code > 3) value = token.value;
            else if (code > 1) {
                int run = static_cast<int>(Read(reader, 6)) + 7;
                if (run * stride + position > 108) run = (108 - position) / stride;
                for (; run > 0; --run, position += stride) output[position] = 0.0f;
                continue;
            } else {
                unsigned length = 7;
                while (Read(reader, 1) == 1) ++length;
                if (Read(reader, 1) != 1) length = 0u - length;
                value = static_cast<float>(__builtin_bit_cast(int, length));
            }
        }
        output[position] = value;
        position += stride;
    } while (position < 108);
}
void CodecCoefficientStream::Prime(const unsigned char* data, void* reader, int detailed) {
    auto& s = NativeState(reader);
    s.bitCount = 8;
    s.byteCursor = data + 1;
    s.currentByte = *data;
    if (!detailed) return;
    WithPrecision([&]<class Real>() {
        s.interleaved = Read(reader, 1);
        s.coefficientThreshold = 32 - Read(reader, 4);
        s.levels[0] = static_cast<float>(Real(Read(reader, 4) + 1) * Real(8));
        // Read-only operands at 0x890d60 and 0x8c5de0, respectively.
        constexpr float step = 0x1.0624dep-10f; // 0x3a83126f: 0.001f
        constexpr float offset = 0x1.0a3d7p+0f; // 0x3f851eb8: 1.04f
        const Real factor = Real(Read(reader, 6)) * Real(step) + Real(offset);
        for (unsigned i = 1; i < 64; ++i) s.levels[i] = static_cast<float>(factor * Real(s.levels[i - 1]));
        for (unsigned i = 0; i < 12; ++i) s.parameters[i] = s.synthesisHistory[i] = 0.0f;
        for (unsigned i = 0; i < 324; ++i) s.history[i] = 0.0f;
    });
}
}
#else
using AliasWord = unsigned __attribute__((may_alias));
using AliasFloat = float __attribute__((may_alias));
template<class T> volatile T& At(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
volatile BitWindow& State(void* reader) {
    return *static_cast<volatile BitWindow*>(reader);
}
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }

// Preserve native signed IDIV, including its zero/overflow fault cases.
unsigned DivideRun(unsigned numerator, unsigned divisor) {
    unsigned quotient, remainder;
    asm volatile("cltd\n\tidivl %[divisor]"
                 : "=&a"(quotient), "=&d"(remainder)
                 : "0"(numerator), [divisor] "rm"(divisor) : "cc");
    return quotient;
}

long double UnsignedSample(unsigned value) {
    long double result = Signed(value);
    if (Signed(value) < 0) result += At<float>(NFS_AT(sharedUnsigned32WrapFloat));
    return result;
}

void StoreCoefficient(volatile unsigned* incoming, unsigned position,
                      long double value) {
    const unsigned output = incoming[2];
    At<AliasFloat>(output + (position << 2)) = static_cast<float>(value);
}

void DecodeDense(volatile unsigned* incoming) {
    void* const reader = reinterpret_cast<void*>(incoming[0]);
    const unsigned output = incoming[2];
    unsigned position = 0;
    do {
        const unsigned code = State(reader).window & 3u;
        float value = 0.0f;
        unsigned taken = 1;
        if (code == 1u) {
            value = At<float>(NFS_AT(earlySharedFloatNegativeTwo));
            taken = 2;
        } else if (code == 3u) {
            value = At<float>(NFS_AT(earlySharedFloatTwo));
            taken = 2;
        }
        At<AliasFloat>(output + (position << 2)) = value;
        CodecCoefficientStream::Drop(reader, taken);
        position += incoming[3];
    } while (Signed(position) < 108);
}

void DecodeZeroRun(volatile unsigned* incoming, void* reader,
                   unsigned& position) {
    unsigned run = CodecCoefficientStream::Read(reader, 6) + 7u;
    if (Signed(run * incoming[3] + position) > 108) {
        run = DivideRun(108u - position, incoming[3]);
    }
    if (Signed(run) <= 0) return;
    do {
        StoreCoefficient(incoming, position, 0.0L);
        position += incoming[3];
    } while (--run != 0);
}

void DecodeUnary(volatile unsigned* incoming, void* reader,
                 unsigned& position) {
    unsigned length = 7;
    while (CodecCoefficientStream::Read(reader, 1) == 1u) ++length;
    if (CodecCoefficientStream::Read(reader, 1) != 1u) length = 0u - length;
    StoreCoefficient(incoming, position, static_cast<long double>(Signed(length)));
    position += incoming[3];
}

void DecodeHuffman(volatile unsigned* incoming) {
    incoming[1] = 0;
    unsigned position = 0;
    do {
        void* const reader = reinterpret_cast<void*>(incoming[0]);
        const unsigned window = State(reader).window & 0xffu;
        const unsigned state = incoming[1];
        const auto& book = Codebook();
        const unsigned prefix = reinterpret_cast<unsigned>(&book.prefix);
        const unsigned code = At<unsigned char>(prefix + (state << 8) + window);
        const unsigned tokens = reinterpret_cast<unsigned>(&book.tokens);
        const auto* const record = reinterpret_cast<const volatile CoefficientToken*>(
            tokens + code * static_cast<unsigned>(sizeof(CoefficientToken)));
        const unsigned taken = record->bits;
        const unsigned nextState = record->nextPage;
        incoming[1] = nextState;
        CodecCoefficientStream::Drop(reader, taken);
        if (code > 3u) {
            const long double value = record->value;
            StoreCoefficient(incoming, position, value);
            position += incoming[3];
        } else {
            void* const runReader = reinterpret_cast<void*>(incoming[0]);
            if (code > 1u) DecodeZeroRun(incoming, runReader, position);
            else DecodeUnary(incoming, runReader, position);
        }
    } while (Signed(position) < 108);
}

} // namespace

unsigned __attribute__((noipa)) CodecCoefficientStream::Read(void* reader,
                                                             unsigned count) {
    auto& state = State(reader);
    const unsigned tables = reinterpret_cast<unsigned>(&codec_detail::Tables());
    const unsigned mask = At<const AliasWord>(tables + (count << 2));
    state.heldBits = state.heldBits - count;
    unsigned window = state.window;
    const unsigned answer = mask & window;
    window >>= count & 31u;
    const unsigned held = state.heldBits;
    state.window = window;
    if (Signed(held) < 8) {
        const unsigned cursor = state.cursor;
        const unsigned byte = At<unsigned char>(cursor);
        const unsigned filled = (byte << (held & 31u)) | window;
        state.cursor = cursor + 1u;
        state.window = filled;
        state.heldBits = held + 8u;
    }
    return answer;
}

void* __attribute__((noipa)) CodecCoefficientStream::Drop(void* reader,
                                                         unsigned count) {
    auto& state = State(reader);
    state.window = state.window >> (count & 31u);
    state.heldBits = state.heldBits - count;
    const unsigned held = state.heldBits;
    const unsigned window = state.window;
    if (Signed(held) < 8) {
        const unsigned cursor = state.cursor;
        const unsigned byte = At<unsigned char>(cursor);
        const unsigned filled = (byte << (held & 31u)) | window;
        state.window = filled;
        state.cursor = cursor + 1u;
        state.heldBits = held + 8u;
    }
    return reader;
}

void CodecCoefficientStream::DecodeIncoming(volatile unsigned* incoming) {
    if (incoming[1] == 0) DecodeDense(incoming);
    else DecodeHuffman(incoming);
}

void CodecCoefficientStream::PrimeIncoming(volatile unsigned* incoming) {
    void* const reader = reinterpret_cast<void*>(incoming[1]);
    const unsigned data = incoming[0];
    const bool detailed = incoming[2] != 0;
    auto& state = State(reader);
    state.heldBits = 8;
    state.cursor = data + 1u;
    state.window = At<unsigned char>(data);
    if (!detailed) return;

    state.interleaved = Read(reader, 1);
    state.coefficientThreshold = 32u - Read(reader, 4);
    const unsigned seed = Read(reader, 4) + 1u;
    incoming[1] = seed;
    state.levels[0] = static_cast<float>(
        UnsignedSample(incoming[1]) * At<float>(NFS_AT(earlySharedFloatEight)));
    const unsigned factorWord = Read(reader, 6);
    incoming[1] = factorWord;
    const long double factor =
        UnsignedSample(incoming[1]) * At<float>(NFS_AT(earlySharedFloat0p001)) +
        At<float>(NFS_AT(rdata_008C5DE0));
    for (unsigned index = 1; index < 64; ++index) {
        state.levels[index] = static_cast<float>(
            factor * static_cast<long double>(state.levels[index - 1]));
    }
    for (unsigned index = 0; index < 12; ++index) {
        state.parameters[index] = 0.0f;
        state.synthesisHistory[index] = 0.0f;
    }
    for (unsigned index = 0; index < 324; ++index) state.history[index] = 0;
}

unsigned __attribute__((naked)) NFS_FASTCALL CodecCoefficientStream::ReadEntry(
    unsigned, void*) {
    asm volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "pop %%edx\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&Read));
}

void __attribute__((naked)) CodecCoefficientStream::Decode(void*, int, float*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&DecodeIncoming));
}

void __attribute__((naked)) NFS_STDCALL CodecCoefficientStream::Prime(
    const unsigned char*, void*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $12"
                 : : "i"(&PrimeIncoming));
}

} // namespace nfs::audio

NFS_BIND_CODE(0x00827acf, nfs::audio::CodecCoefficientStream::ReadEntry);
NFS_DIAGNOSTIC_CODE(0x00827acf, nfs::audio::CodecCoefficientStream::ReadEntry);
NFS_BIND_CODE(0x00827b07, nfs::audio::CodecCoefficientStream::Drop);
NFS_DIAGNOSTIC_CODE(0x00827b07, nfs::audio::CodecCoefficientStream::Drop);
NFS_BIND_CODE(0x00827b3a, nfs::audio::CodecCoefficientStream::Decode);
NFS_DIAGNOSTIC_CODE(0x00827b3a, nfs::audio::CodecCoefficientStream::Decode);
NFS_BIND_CODE(0x008283ff, nfs::audio::CodecCoefficientStream::Prime);
NFS_DIAGNOSTIC_CODE(0x008283ff, nfs::audio::CodecCoefficientStream::Prime);

#endif
