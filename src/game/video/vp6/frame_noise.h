#pragma once
namespace nfs::video {
// The selected CPU routine processes either individual bytes or whole SIMD groups.
enum class NoiseRoutine { Scalar, EightPixels, SixteenPixels };
void AddFrameNoise(unsigned char* rows, unsigned width, unsigned height,
                   int pitch, int level, NoiseRoutine routine);
}
