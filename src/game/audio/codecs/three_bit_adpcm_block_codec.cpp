#include "game/audio/codecs/three_bit_adpcm_block_codec.h"
#include "game/audio/codecs/three_bit_adpcm_quantizer.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
using RawWord = unsigned __attribute__((may_alias));
using RawShort = short __attribute__((may_alias));
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
unsigned Word(int value) { return static_cast<unsigned>(value); }
volatile RawWord& Cell(unsigned address) {
    return *reinterpret_cast<volatile RawWord*>(address);
}
volatile RawShort& Half(unsigned address) {
    return *reinterpret_cast<volatile RawShort*>(address);
}
volatile unsigned char& Byte(unsigned address) {
    return *reinterpret_cast<volatile unsigned char*>(address);
}
int ClampPredictor(int value) {
    if (value < -8191) return -8191;
    if (value > 8191) return 8191;
    return value;
}
constexpr short kIndexAdjustments[4] = {-2, -1, 2, 5};

int AdvanceIndex(int index, unsigned code) {
    const int delta = kIndexAdjustments[code & 3u];
    const int advanced = Signed(Word(index) + Word(delta));
    if (advanced < 0) return 0;
    const int limit = static_cast<int>(ThreeBitAdpcmQuantizer::StepCount()) - 1;
    return advanced > limit ? limit : advanced;
}
} // namespace

int __attribute__((noipa)) ThreeBitAdpcmBlockCodec::EncodeIncoming(
    volatile unsigned* incoming) {
    const unsigned initialState = incoming[0];
    const unsigned header = Cell(initialState + 8u);
    const unsigned start = incoming[1];
    Cell(start) = header;
    const int initialCount = Signed(incoming[3]);
    // Header publication may alias the state. Native reloads both halves.
    int predictor = Half(initialState + 8u);
    unsigned cursor = start + 4u;
    int index = Half(initialState + 10u);
    incoming[1] = 0;
    unsigned finalState = initialState;
    if (initialCount > 0) {
        unsigned char codes[8];
        for (;;) {
            const unsigned source = incoming[2];
            const int sample = Half(source);
            const int difference = Signed(Word(sample / 4) - Word(predictor));
            incoming[2] = source + 2u;
            const int delta = ClampPredictor(difference);
            const int step = ThreeBitAdpcmQuantizer::Step(index);
            const unsigned code = Word(ThreeBitAdpcmQuantizer::Quantize(step, delta));
            predictor = ClampPredictor(Signed(Word(predictor) +
                Word(ThreeBitAdpcmQuantizer::Reconstruct(step, code))));
            index = AdvanceIndex(index, code);
            // The original output formal now holds the loop counter. Capture it
            // before packet stores, then read the count before publishing +1.
            const unsigned counter = incoming[1];
            const unsigned slot = counter & 7u;
            codes[slot] = static_cast<unsigned char>(code);
            if (slot == 7u) {
                unsigned char byte = static_cast<unsigned char>(codes[2] << 3);
                byte = static_cast<unsigned char>(byte | codes[1]);
                byte = static_cast<unsigned char>(byte << 3);
                Byte(cursor) = static_cast<unsigned char>(byte | codes[0]);
                byte = static_cast<unsigned char>(codes[5] << 3);
                byte = static_cast<unsigned char>(byte | codes[4]);
                byte = static_cast<unsigned char>(byte << 3);
                byte = static_cast<unsigned char>(byte | codes[3]);
                byte = static_cast<unsigned char>(byte << 1);
                Byte(cursor + 1u) = static_cast<unsigned char>(byte | (codes[2] >> 2));
                byte = static_cast<unsigned char>(codes[7] << 3);
                byte = static_cast<unsigned char>(byte | codes[6]);
                byte = static_cast<unsigned char>(byte << 2);
                Byte(cursor + 2u) = static_cast<unsigned char>(byte | (codes[5] >> 1));
                cursor += 3u;
            }
            const int count = Signed(incoming[3]);
            const unsigned next = counter + 1u;
            incoming[1] = next;
            if (Signed(next) >= count) break;
        }
        finalState = incoming[0];
    }
    Half(finalState + 10u) = static_cast<short>(index);
    Half(finalState + 8u) = static_cast<short>(predictor);
    return Signed(cursor - start);
}

int __attribute__((noipa)) ThreeBitAdpcmBlockCodec::DecodeIncoming(
    volatile unsigned* incoming) {
    const unsigned start = incoming[1];
    const unsigned packed = incoming[2];
    const unsigned header = Cell(packed);
    int index = Signed(header) >> 16;
    if (!ThreeBitAdpcmQuantizer::HasStepIndex(index)) return kRejectedBlock;
    incoming[2] = Word(static_cast<short>(header));
    const int total = Signed((incoming[3] << 3) - 32u) / 3;
    unsigned source = packed + 4u;
    incoming[3] = 0;
    if (total > 0) {
        unsigned char codes[8];
        for (;;) {
            const unsigned slot = incoming[3] & 7u;
            if (slot == 0u) {
                const unsigned char first = Byte(source);
                const unsigned char second = Byte(source + 1u);
                const unsigned char third = Byte(source + 2u);
                codes[0] = first;
                codes[1] = static_cast<unsigned char>(first >> 3);
                codes[2] = static_cast<unsigned char>(
                    static_cast<unsigned char>(second << 2) | (first >> 6));
                codes[3] = static_cast<unsigned char>(second >> 1);
                codes[4] = static_cast<unsigned char>(second >> 4);
                codes[5] = static_cast<unsigned char>(
                    static_cast<unsigned char>(third << 1) | (second >> 7));
                codes[6] = static_cast<unsigned char>(third >> 2);
                codes[7] = static_cast<unsigned char>(third >> 5);
                source += 3u;
            }
            const int step = ThreeBitAdpcmQuantizer::Step(index);
            const unsigned code = codes[slot] & 7u;
            const int difference = ThreeBitAdpcmQuantizer::Reconstruct(step, code);
            const int predictor = Signed(incoming[2] + Word(difference));
            incoming[2] = Word(predictor);
            if (predictor < -8191) incoming[2] = Word(-8191);
            else if (predictor > 8191) incoming[2] = Word(8191);
            index = AdvanceIndex(index, code);
            const unsigned output = incoming[1];
            const unsigned sample = incoming[2] << 2;
            Cell(output) = Cell(output) + sample;
            incoming[1] = output + 4u;
            const unsigned next = incoming[3] + 1u;
            incoming[3] = next;
            if (Signed(next) >= total) break;
        }
    }
    return Signed(incoming[1] - start) >> 2;
}

void* ThreeBitAdpcmBlockCodec::Reset(void* state) {
    Cell(reinterpret_cast<unsigned>(state) + 8u) = 0;
    return state;
}

int __attribute__((naked)) ThreeBitAdpcmBlockCodec::Encode(
    void*, void*, const short*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&EncodeIncoming) : "memory");
}
int __attribute__((naked)) ThreeBitAdpcmBlockCodec::DecodeIntoMix(
    void*, int*, const void*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&DecodeIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x008664d0, nfs::audio::ThreeBitAdpcmBlockCodec::Encode);
NFS_DIAGNOSTIC_CODE(0x008664d0, nfs::audio::ThreeBitAdpcmBlockCodec::Encode);
NFS_BIND_CODE(0x00866670, nfs::audio::ThreeBitAdpcmBlockCodec::DecodeIntoMix);
NFS_DIAGNOSTIC_CODE(0x00866670, nfs::audio::ThreeBitAdpcmBlockCodec::DecodeIntoMix);
NFS_BIND_CODE(0x008667f0, nfs::audio::ThreeBitAdpcmBlockCodec::Reset);
NFS_DIAGNOSTIC_CODE(0x008667f0, nfs::audio::ThreeBitAdpcmBlockCodec::Reset);
