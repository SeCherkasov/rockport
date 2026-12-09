#if defined(__x86_64__)
#include "game/audio/codec/synthesis_filter.h"
#include "game/audio/codec/frame_decoder.h"
#include "game/audio/codec/codec_decoder.h"
#include "game/math/calculation.h"
namespace nfs::audio { namespace {
constexpr unsigned kTaps = 12;
constexpr unsigned char kSumOrder[kTaps][kTaps] = {
    {8, 4, 0, 9, 5, 1, 11, 10, 6, 2, 7, 3},
    {8, 4, 0, 9, 5, 1, 10, 6, 2, 11, 7, 3},
    {8, 4, 0, 9, 5, 1, 6, 2, 11, 10, 7, 3},
    {8, 4, 0, 5, 1, 9, 6, 2, 11, 10, 7, 3},
    {4, 0, 8, 5, 1, 9, 6, 2, 11, 10, 7, 3},
    {4, 0, 8, 5, 1, 9, 6, 2, 11, 10, 3, 7},
    {4, 0, 8, 5, 1, 9, 2, 11, 10, 6, 3, 7},
    {4, 0, 8, 1, 9, 5, 2, 11, 10, 6, 3, 7},
    {0, 8, 4, 1, 9, 5, 2, 11, 10, 6, 3, 7},
    {0, 8, 4, 1, 9, 5, 2, 11, 10, 6, 7, 3},
    {0, 8, 4, 1, 9, 5, 11, 10, 6, 2, 7, 3},
    {0, 8, 4, 9, 5, 1, 11, 10, 6, 2, 7, 3},
};
}
void CodecSynthesisFilter::Process(CodecDecoder* self, int first, volatile unsigned& turnsCell) {
    float coefficients[12];
    CodecFrameDecoder::ReflectionToDirect(self->parameters, coefficients);
    const int turns = __builtin_bit_cast(int, static_cast<unsigned>(turnsCell));
    nfs::math::WithPrecision([&]<class Real>() {
        float* output = self->output + first;
        for (int turn = 0; turn < turns; ++turn, output += 12) {
            for (unsigned sample = 0; sample < 12; ++sample) {
                const auto* order = kSumOrder[sample];
                unsigned slot = order[0];
                Real sum = Real(coefficients[(slot + sample) % 12]) * Real(self->synthesisHistory[slot]);
                for (unsigned tap = 1; tap < 12; ++tap) {
                    slot = order[tap];
                    sum = sum + Real(coefficients[(slot + sample) % 12]) * Real(self->synthesisHistory[slot]);
                }
                const Real value = sum + Real(output[sample]);
                volatile float result = static_cast<float>(value);
                turnsCell = __builtin_bit_cast(unsigned, static_cast<float>(result));
                self->synthesisHistory[11 - sample] = static_cast<float>(value);
                output[sample] = static_cast<float>(value);
            }
        }
    });
}
}
#else
#include "game/audio/codec/synthesis_filter.h"
#include "game/audio/codec/frame_decoder.h"
#include "core/hook.h"

#include <cstddef>

namespace nfs::audio {
namespace {
constexpr unsigned kTaps = 12;

// A view only: allocation, reset and lifetime remain with CodecDecoder.
struct __attribute__((may_alias)) SynthesisState {
    unsigned char unk_00[0x114];
    float reflection[kTaps];
    float history[kTaps];
    unsigned char unk_174[0x510];
    float output[432];
};
static_assert(offsetof(SynthesisState, reflection) == 0x114);
static_assert(offsetof(SynthesisState, history) == 0x144);
static_assert(offsetof(SynthesisState, output) == 0x684);
static_assert(sizeof(SynthesisState) == 0xd44);
using AliasedFloat = float __attribute__((may_alias));

// Product order follows the native unrolled ring. Each history read is
// fresh, including history already published by this turn's earlier samples.
constexpr unsigned char kSumOrder[kTaps][kTaps] = {
    {8, 4, 0, 9, 5, 1, 11, 10, 6, 2, 7, 3},
    {8, 4, 0, 9, 5, 1, 10, 6, 2, 11, 7, 3},
    {8, 4, 0, 9, 5, 1, 6, 2, 11, 10, 7, 3},
    {8, 4, 0, 5, 1, 9, 6, 2, 11, 10, 7, 3},
    {4, 0, 8, 5, 1, 9, 6, 2, 11, 10, 7, 3},
    {4, 0, 8, 5, 1, 9, 6, 2, 11, 10, 3, 7},
    {4, 0, 8, 5, 1, 9, 2, 11, 10, 6, 3, 7},
    {4, 0, 8, 1, 9, 5, 2, 11, 10, 6, 3, 7},
    {0, 8, 4, 1, 9, 5, 2, 11, 10, 6, 3, 7},
    {0, 8, 4, 1, 9, 5, 2, 11, 10, 6, 7, 3},
    {0, 8, 4, 1, 9, 5, 11, 10, 6, 2, 7, 3},
    {0, 8, 4, 9, 5, 1, 11, 10, 6, 2, 7, 3},
};

long double Accumulate(const float* coefficients, volatile SynthesisState& state,
                       unsigned sample) {
    const auto* const order = kSumOrder[sample];
    unsigned slot = order[0];
    long double sum = static_cast<long double>(coefficients[(slot + sample) % kTaps]) *
                      state.history[slot];
    for (unsigned tap = 1; tap < kTaps; ++tap) {
        slot = order[tap];
        sum = sum + static_cast<long double>(coefficients[(slot + sample) % kTaps]) *
                    state.history[slot];
    }
    return sum;
}

void ProcessTurn(const float* coefficients, volatile SynthesisState& state,
                 unsigned samples, volatile unsigned& turnCell) {
    auto& resultCell = *reinterpret_cast<volatile AliasedFloat*>(&turnCell);
    for (unsigned sample = 0; sample < kTaps; ++sample) {
        const unsigned address = samples + (sample << 2);
        auto& output = *reinterpret_cast<volatile AliasedFloat*>(address);
        const long double feedback = Accumulate(coefficients, state, sample);
        const long double value = feedback + output;
        // 827DE1/4/A and each subsequent triple: publish to the actual
        // incoming word, then reverse history, then output. All three
        // conversions use the same wide value, never a rounded readback.
        // C++ casts may share a rounded F32 temporary. Keep the original
        // wide operand live through all three stores, including underflow.
        asm volatile("fsts %[cell]\n\t"
                     "fsts %[history]\n\t"
                     "fstps %[output]"
                     : [cell] "=m"(resultCell),
                       [history] "=m"(state.history[kTaps - 1 - sample]),
                       [output] "=m"(output)
                     : "t"(value) : "memory", "st");
    }
}
} // namespace

void __attribute__((noipa)) CodecSynthesisFilter::Process(
    CodecDecoder* decoder, int first, volatile unsigned& turnCell) {
    auto& state = *reinterpret_cast<volatile SynthesisState*>(decoder);
    // Native captures the output address before ReflectionToDirect, but
    // loads its original count cell only after that provider returns.
    unsigned samples = reinterpret_cast<unsigned>(decoder) + 0x684u +
                       (__builtin_bit_cast(unsigned, first) << 2);
    float coefficients[kTaps];
    CodecFrameDecoder::ReflectionToDirect(
        const_cast<const float*>(state.reflection), coefficients);
    int turns = __builtin_bit_cast(int, static_cast<unsigned>(turnCell));
    if (turns <= 0) return;
    do {
        ProcessTurn(coefficients, state, samples, turnCell);
        samples += 0x30u;
    } while (--turns != 0);
}

void __attribute__((naked)) CodecSynthesisFilter::Entry(unsigned) {
    asm volatile("lea 4(%%esp),%%ecx\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[process]\n\t"
                 "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
                 : : [process] "i"(&CodecSynthesisFilter::Process)
                 : "eax", "ecx", "edx", "memory", "cc",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)",
                   "st(5)", "st(6)", "st(7)");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00827d27, nfs::audio::CodecSynthesisFilter::Entry);
NFS_DIAGNOSTIC_CODE(0x00827d27, nfs::audio::CodecSynthesisFilter::Entry);

#endif
