#if defined(__x86_64__)
#include "game/audio/codec/frame_decoder.h"
#include "game/audio/codec/codec_decoder.h"
#include "game/audio/codec/synthesis_filter.h"
#include "game/audio/codec/coefficient_stream.h"
#include "game/audio/codec/coefficient_tables.h"
#include "game/math/calculation.h"
namespace nfs::audio {
void CodecFrameDecoder::ReflectionToDirect(const float* parameters, float* output) {
    nfs::math::WithPrecision([&]<class Real>() {
        volatile float history[12], direct[12];
        for (int i = 10; i >= 0; --i) history[i + 1] = parameters[i];
        history[0] = 1.0f;
        for (unsigned n = 0; n < 12; ++n) {
            Real sum = -(Real(history[11]) * Real(parameters[11]));
            for (int i = 10; i >= 0; --i) {
                sum = sum - Real(history[i]) * Real(parameters[i]);
                history[i + 1] = static_cast<float>(sum * Real(parameters[i]) + Real(history[i]));
            }
            history[0] = static_cast<float>(sum);
            direct[n] = static_cast<float>(sum);
            for (unsigned i = 0; i < n; ++i) sum = sum - Real(output[i]) * Real(direct[n - 1 - i]);
            output[n] = static_cast<float>(sum);
        }
    });
}
void CodecFrameDecoder::Decode(CodecDecoder* self) {
    nfs::math::WithPrecision([&]<class Real>() {
        float padded[118];
        float* coefficients = padded + 5;
        volatile float steps[12];
        const int first = CodecCoefficientStream::Read(self, 6);
        // Read-only 0x8910f0, 0x8a7ddc, and 0x8933d4, with their exact F32 values.
        constexpr float quarter = 0x1p-2f;
        constexpr float oneFifteenth = 0x1.111112p-4f;
        constexpr float half = 0x1p-1f;
        const Real scale = quarter;
        const auto& table = codec_detail::Tables().levels;
        const int mode = first < self->coefficientThreshold ? 1 : 0;
        steps[0] = static_cast<float>((Real(table[first]) - Real(self->parameters[0])) * scale);
        for (unsigned i = 1; i < 12; ++i) {
            const unsigned code = CodecCoefficientStream::Read(self, i >= 4 ? 5 : 6);
            steps[i] = static_cast<float>((Real(table[code + (i >= 4 ? 16 : 0)]) - Real(self->parameters[i])) * scale);
        }
        float* output = self->output;
        for (unsigned position = 216; position < 648; position += 108) {
            const unsigned lag = CodecCoefficientStream::Read(self, 8);
            const unsigned back = position - lag;
            const unsigned rawGain = CodecCoefficientStream::Read(self, 4);
            volatile float gain = static_cast<float>(Real(rawGain) * Real(oneFifteenth));
            const unsigned which = CodecCoefficientStream::Read(self, 6);
            volatile float level = self->levels[which];
            if (self->interleaved) {
                const unsigned phase = CodecCoefficientStream::Read(self, 1);
                const unsigned empty = CodecCoefficientStream::Read(self, 1);
                CodecCoefficientStream::Decode(self, mode, coefficients + phase, 2);
                if (empty) {
                    for (unsigned i = 1 - phase; i < 108; i += 2) coefficients[i] = 0.0f;
                } else {
                    for (unsigned i = 0; i < 5; ++i) padded[i] = padded[113 + i] = 0.0f;
                    for (unsigned i = 11 - phase, left = 54; left; --left, i += 2) {
                        const Real outer = (Real(padded[i - 10]) + Real(padded[i])) * Real(__builtin_bit_cast(float, 0x3c93b945u));
                        const Real middle = (Real(padded[i - 8]) + Real(padded[i - 2])) * Real(__builtin_bit_cast(float, 0x3deaaefbu));
                        const Real inner = (Real(padded[i - 6]) + Real(padded[i - 4])) * Real(__builtin_bit_cast(float, 0x3f18ee49u));
                        padded[i - 5] = static_cast<float>(outer - middle + inner);
                    }
                    level = static_cast<float>(Real(level) * Real(half));
                }
            } else CodecCoefficientStream::Decode(self, mode, coefficients, 1);
            const float* history = self->history + back;
            for (unsigned i = 0; i < 108; ++i) {
                const Real excitation = Real(level) * Real(coefficients[i]);
                const Real feedback = Real(gain) * Real(history[i]);
                *output++ = static_cast<float>(excitation + feedback);
            }
        }
        CopyCodecSamples(self->history, self->output + 108, 324 * sizeof(float));
        constexpr int firstSample[4] = {0, 12, 24, 36};
        for (unsigned pass = 0; pass < 4; ++pass) {
            for (unsigned i = 0; i < 12; ++i)
                self->parameters[i] = static_cast<float>(Real(steps[i]) + Real(self->parameters[i]));
            volatile unsigned turns = pass == 3 ? 33 : 1;
            CodecSynthesisFilter::Process(self, firstSample[pass], turns);
        }
    });
}
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/audio/codec/frame_decoder.h"
#include "game/audio/device/sound_profile_tables.h"
#include "game/audio/codec/synthesis_filter.h"
#include "core/hook.h"
#include "game/audio/codec/coefficient_stream.h"
#include "game/audio/codec/coefficient_tables.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::audio {

namespace {
constexpr unsigned kOrder = 12;
constexpr unsigned kBlockSamples = 108;

constexpr float kInnerTap = __builtin_bit_cast(float, 0x3f18ee49u);
constexpr float kMiddleTap = __builtin_bit_cast(float, 0x3deaaefbu);
constexpr float kOuterTap = __builtin_bit_cast(float, 0x3c93b945u);

// A view of the frame-owned prefix; CodecDecoder owns the allocation and
// the delivery fields after this prefix. No new allocation is introduced.
struct __attribute__((may_alias)) FrameState {
    const unsigned char* byteCursor;
    unsigned currentByte;
    unsigned bitCount;
    int interleaved;
    int coefficientThreshold;
    float levels[64];
    float parameters[kOrder];
    float synthesisHistory[kOrder];
    float history[324];
    float output[432];
};
static_assert(offsetof(FrameState, levels) == 0x14);
static_assert(offsetof(FrameState, parameters) == 0x114);
static_assert(offsetof(FrameState, history) == 0x174);
static_assert(offsetof(FrameState, output) == 0x684);
static_assert(sizeof(FrameState) == 0xd44);

struct FrameScratch {
    float paddedCoefficients[118];
    volatile float parameterSteps[kOrder];
    float* Coefficients() { return paddedCoefficients + 5; }
};

template<class T> volatile T& At(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& Global(unsigned address) { return At<T>(address); }
unsigned Word(int value) { return __builtin_bit_cast(unsigned, value); }
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
unsigned Address(const volatile void* value) {
    return reinterpret_cast<unsigned>(value);
}
int ReadBits(FrameState* state, unsigned count) {
    return Signed(CodecCoefficientStream::Read(state, count));
}

int ReadParameterSteps(FrameState* self, FrameScratch& scratch) {
    auto& state = *static_cast<volatile FrameState*>(self);
    const int first = ReadBits(self, 6);
    // The native scale is first read after the initial bit-reader callback,
    // then held at x87 width across the remaining eleven callbacks.
    const long double scale = NFS_OBJ(sharedFloatQuarter);
    const auto& levels = codec_detail::Tables().levels;
    const long double firstLevel = levels[Word(first)];
    const int mode = first < state.coefficientThreshold ? 1 : 0;
    scratch.parameterSteps[0] = static_cast<float>(
        (firstLevel - state.parameters[0]) * scale);
    for (unsigned index = 1; index < kOrder; ++index) {
        const bool shortCode = index >= 4;
        const int code = ReadBits(self, shortCode ? 5 : 6);
        const unsigned firstLevelIndex = shortCode ? codec_detail::kShortLevelStart : 0u;
        const long double level = levels[firstLevelIndex + Word(code)];
        scratch.parameterSteps[index] = static_cast<float>(
            (level - state.parameters[index]) * scale);
    }
    return mode;
}

void FillInterleaved(FrameState* self, int mode, FrameScratch& scratch,
                     volatile float& level) {
    const unsigned phase = Word(ReadBits(self, 1));
    const int empty = ReadBits(self, 1);
    const unsigned phaseBytes = phase << 2;
    const unsigned coefficients = Address(scratch.Coefficients());
    CodecCoefficientStream::Decode(self, mode, reinterpret_cast<float*>(coefficients + phaseBytes), 2);
    if (empty != 0) {
        unsigned target = coefficients + 4u - phaseBytes;
        for (unsigned left = 54; left != 0; --left, target += 8u) {
            At<float>(target) = 0.0f;
        }
        return;
    }

    for (unsigned pad = 0; pad < 5; ++pad) scratch.paddedCoefficients[pad] = 0.0f;
    for (unsigned pad = 113; pad < 118; ++pad) scratch.paddedCoefficients[pad] = 0.0f;
    unsigned at = Address(scratch.paddedCoefficients) + 44u - phaseBytes;
    const volatile float& outerTap = kOuterTap;
    const volatile float& middleTap = kMiddleTap;
    const volatile float& innerTap = kInnerTap;
    for (unsigned left = 54; left != 0; --left, at += 8u) {
        const long double outer = (static_cast<long double>(At<float>(at - 40u)) +
                                   At<float>(at)) * outerTap;
        const long double middle = (static_cast<long double>(At<float>(at - 32u)) +
                                    At<float>(at - 8u)) * middleTap;
        const long double inner = (static_cast<long double>(At<float>(at - 24u)) +
                                   At<float>(at - 16u)) * innerTap;
        At<float>(at - 20u) = static_cast<float>(outer - middle + inner);
    }
    level = static_cast<float>(static_cast<long double>(level) *
                               NFS_OBJ(sharedGeneralHalf));
}

void MixBlock(FrameState* self, FrameScratch& scratch, unsigned back,
              float gain, float level, unsigned& output) {
    unsigned history = Address(self->history) + (back << 2);
    const unsigned coefficients = Address(scratch.Coefficients());
    for (unsigned index = 0; index < kBlockSamples; ++index) {
        const long double excitation = static_cast<long double>(level) *
                                       At<float>(coefficients + (index << 2));
        const long double feedback = static_cast<long double>(gain) * At<float>(history);
        At<float>(output) = static_cast<float>(excitation + feedback);
        history += 4u;
        output += 4u;
    }
}

void AdvanceAndSynthesise(FrameState* self, FrameScratch& scratch) {
    auto& state = *static_cast<volatile FrameState*>(self);
    const unsigned base = Address(self);
    const auto copy = static_cast<CodecCopyCallback volatile&>(SoundProfileState().copyCallback);
    copy(reinterpret_cast<void*>(base + 0x174u),
         reinterpret_cast<const void*>(base + 0x834u), 0x510u);
    constexpr int first[4] = {0, 12, 24, 36};
    constexpr int count[4] = {1, 1, 1, 33};
    for (unsigned pass = 0; pass < 4; ++pass) {
        for (unsigned index = 0; index < kOrder; ++index) {
            const long double step = scratch.parameterSteps[index];
            state.parameters[index] = static_cast<float>(step + state.parameters[index]);
        }
        volatile unsigned turns = static_cast<unsigned>(count[pass]);
        CodecSynthesisFilter::Process(reinterpret_cast<CodecDecoder*>(self),
                                      first[pass], turns);
    }
}
} // namespace

void CodecFrameDecoder::DecodeIncoming(volatile unsigned* incoming) {
    auto* const self = reinterpret_cast<FrameState*>(incoming[0]);
    auto& state = *static_cast<volatile FrameState*>(self);
    FrameScratch scratch;
    const int mode = ReadParameterSteps(self, scratch);
    unsigned output = Address(self->output);
    // 828560/828574/8286A7: the original decoder formal is subsequently
    // the live history-position cell, observable through aliased input.
    incoming[0] = 0xd8;
    do {
        const int lag = ReadBits(self, 8);
        const unsigned back = incoming[0] - Word(lag);
        const int rawGain = ReadBits(self, 4);
        long double wideGain = rawGain;
        if (rawGain < 0) wideGain += NFS_OBJ(sharedUnsigned32WrapFloat);
        volatile float gain = static_cast<float>(wideGain * NFS_OBJ(sharedFloatOneFifteenth));
        const int which = ReadBits(self, 6);
        const bool interleaved = state.interleaved != 0;
        volatile float level = At<float>(Address(self->levels) + (Word(which) << 2));
        if (interleaved) FillInterleaved(self, mode, scratch, level);
        else CodecCoefficientStream::Decode(self, mode, scratch.Coefficients(), 1);
        MixBlock(self, scratch, back, gain, level, output);
        incoming[0] = incoming[0] + 0x6cu;
    } while (Signed(incoming[0]) < 0x288);
    AdvanceAndSynthesise(self, scratch);
}

void CodecFrameDecoder::ReflectionIncoming(const float* parameters,
                                            volatile unsigned* outputCell) {
    volatile float history[kOrder];
    volatile float direct[kOrder];
    const unsigned source = Address(parameters);
    for (int index = 10; index >= 0; --index) {
        history[index + 1] = static_cast<float>(
            static_cast<long double>(At<float>(source + (Word(index) << 2))));
    }
    // The first output-pointer read follows the initial history copy;
    // final stores retain it while correction terms reread the formal.
    const unsigned heldOutput = outputCell[0];
    history[0] = 1.0f;
    for (unsigned n = 0; n < kOrder; ++n) {
        long double sum = -(static_cast<long double>(history[11]) * At<float>(source + 44u));
        for (int index = 10; index >= 0; --index) {
            const unsigned parameter = source + (Word(index) << 2);
            sum = sum - static_cast<long double>(history[index]) * At<float>(parameter);
            history[index + 1] = static_cast<float>(
                sum * At<float>(parameter) + history[index]);
        }
        history[0] = static_cast<float>(sum);
        direct[n] = static_cast<float>(sum);
        for (unsigned index = 0; index < n; ++index) {
            const unsigned freshOutput = outputCell[0];
            const long double prior = At<float>(freshOutput + (index << 2));
            sum = sum - prior * direct[n - 1u - index];
        }
        At<float>(heldOutput + (n << 2)) = static_cast<float>(sum);
    }
}

void __attribute__((naked)) CodecFrameDecoder::Decode(CodecDecoder*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&DecodeIncoming));
}

void __attribute__((naked)) CodecFrameDecoder::ReflectionToDirect(const float*, float*) {
    asm volatile("lea 8(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                 : : "i"(&ReflectionIncoming));
}

void __attribute__((naked)) CodecFrameDecoder::ReflectionEntry(float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                 : : "i"(&ReflectionIncoming));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x008284c6, nfs::audio::CodecFrameDecoder::Decode);
NFS_DIAGNOSTIC_CODE(0x008284c6, nfs::audio::CodecFrameDecoder::Decode);
NFS_BIND_CODE(0x00827c9b, nfs::audio::CodecFrameDecoder::ReflectionEntry);
NFS_DIAGNOSTIC_CODE(0x00827c9b, nfs::audio::CodecFrameDecoder::ReflectionEntry);

#endif
