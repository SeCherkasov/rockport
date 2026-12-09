#pragma once

namespace nfs::audio {
// Three-bit codes select a sign and two magnitude increments from the shared
// adaptive step ladder. Block encoders and mixing decoders use the same rules.
class ThreeBitAdpcmQuantizer {
public:
    static constexpr unsigned kStepCapacity = 64;
    static constexpr bool HasStepIndex(int index) {
        return static_cast<unsigned>(index) < kStepCapacity;
    }

    static void BuildStepTable();
    static int Quantize(int step, int difference);
    static int Reconstruct(int step, unsigned code);
    static short Step(int index);
    static short StepCount();
};
} // namespace nfs::audio
