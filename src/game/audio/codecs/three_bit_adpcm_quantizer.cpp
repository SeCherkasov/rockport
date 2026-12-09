#include "game/audio/codecs/three_bit_adpcm_quantizer.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
namespace {
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
struct StepTable {
    short values[ThreeBitAdpcmQuantizer::kStepCapacity];
    short count;
};
// Only the generated entries are written. The decoder still accepts all
// physical entries, including the zero-initialized tail.
constinit StepTable gStepTable{};

volatile short& Count() {
    return gStepTable.count;
}
volatile short& StepCell(int index) {
    return gStepTable.values[index];
}
} // namespace

void ThreeBitAdpcmQuantizer::BuildStepTable() {
    short count = 0;
    Count() = 0;
    int previous = 0;
    int value = 300;
    do {
        const int step = value / 100;
        if (step != previous) {
            previous = step;
            StepCell(count) = static_cast<short>(step);
            ++count;
        }
        value = value * 120 / 100;
    } while (value < 0xc7f9c);
    Count() = count;
}

int ThreeBitAdpcmQuantizer::Quantize(int step, int difference) {
    unsigned code = 0;
    if (difference < 0) {
        code = 4;
        difference = Signed(0u - static_cast<unsigned>(difference));
    }
    if (difference >= step) {
        code |= 2;
        difference = Signed(static_cast<unsigned>(difference) -
                            static_cast<unsigned>(step));
    }
    step >>= 1;
    if (difference >= step) code |= 1;
    return static_cast<int>(code);
}

int ThreeBitAdpcmQuantizer::Reconstruct(int step, unsigned code) {
    unsigned difference = (code & 2u) != 0 ? static_cast<unsigned>(step) : 0u;
    step >>= 1;
    if ((code & 1u) != 0) difference += static_cast<unsigned>(step);
    step >>= 1;
    difference += static_cast<unsigned>(step);
    if ((code & 4u) != 0) difference = 0u - difference;
    return Signed(difference);
}

short ThreeBitAdpcmQuantizer::Step(int index) {
    if (!HasStepIndex(index)) return 0;
    return StepCell(index);
}
short ThreeBitAdpcmQuantizer::StepCount() { return Count(); }

// The native scalar helpers pass their data in EDX/ECX and ECX/stack,
// respectively; ordinary callers use the meaningful two-argument methods.
int NFS_REGPARM3 QuantizeThreeBitAdpcm(unsigned, int step, int difference) {
    return ThreeBitAdpcmQuantizer::Quantize(step, difference);
}
int NFS_REGPARM3 ReconstructThreeBitAdpcm(unsigned, unsigned, int step,
                                       unsigned code) {
    return ThreeBitAdpcmQuantizer::Reconstruct(step, code);
}
} // namespace nfs::audio

NFS_BIND_CODE(0x008663e0, nfs::audio::QuantizeThreeBitAdpcm);
NFS_DIAGNOSTIC_CODE(0x008663e0, nfs::audio::QuantizeThreeBitAdpcm);
NFS_BIND_CODE(0x00866400, nfs::audio::ReconstructThreeBitAdpcm);
NFS_DIAGNOSTIC_CODE(0x00866400, nfs::audio::ReconstructThreeBitAdpcm);
NFS_BIND_CODE(0x00866430, nfs::audio::ThreeBitAdpcmQuantizer::BuildStepTable);
NFS_DIAGNOSTIC_CODE(0x00866430, nfs::audio::ThreeBitAdpcmQuantizer::BuildStepTable);
