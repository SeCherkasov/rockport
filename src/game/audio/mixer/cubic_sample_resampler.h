#pragma once

namespace nfs::audio {

// Four-point interpolation callbacks installed by ResamplerStage. Scalar and
// vector modes intentionally retain their different fractional resolutions
// and cubic/fourth-power polynomial evaluation.
class CubicSampleResampler {
public:
    using Entry = void (*)(int count, const float* source, float* destination,
                          int* index, unsigned* fraction,
                          unsigned stepWhole, unsigned stepFraction);
    static Entry Select(bool vector) { return vector ? &Vector : &Scalar; }
    static void Scalar(int, const float*, float*, int*, unsigned*, unsigned, unsigned);
    static void Vector(int, const float*, float*, int*, unsigned*, unsigned, unsigned);

private:
    static void ScalarIncoming(volatile unsigned*);
    static void VectorIncoming(volatile unsigned*, unsigned nativeParkAddress);
};
} // namespace nfs::audio
