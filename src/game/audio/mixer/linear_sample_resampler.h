#pragma once

namespace nfs::audio {

// Both implementations share the native seven-word resampler callback.
// The integer and fractional position are separate writable caller cells.
class LinearSampleResampler {
public:
    using Entry = void (*)(int count, const float* source, float* destination,
                          int* index, unsigned* fraction,
                          int stepWhole, unsigned stepFraction);

    static Entry Select(bool vector) { return vector ? &Vector : &Scalar; }
    static void Scalar(int, const float*, float*, int*, unsigned*, int, unsigned);
    static void Vector(int, const float*, float*, int*, unsigned*, int, unsigned);

private:
    static void ScalarIncoming(volatile unsigned*);
    static void VectorIncoming(volatile unsigned*);
};
} // namespace nfs::audio
