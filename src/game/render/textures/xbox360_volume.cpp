#include "game/render/textures/xbox360_volume.h"
#include "platform/render/native.h"

#include <bit>
#include <xmmintrin.h>

namespace nfs::render {
namespace {
namespace native = platform::render::native;
namespace gpu = platform::render::gpu;

// Same recurrence and OLD-seed return as RandomBelow at 0x0045DA30.
unsigned DrawByte(std::uint32_t& seed) {
    const auto old = seed;
    const auto c = old ^ 0x1d872b41u;
    const auto t = c ^ (c >> 5);
    seed = (t << 27) ^ t ^ c;
    return old & 255u;
}

[[gnu::target("sse2")]] std::byte ScaledByte(unsigned value, std::uint32_t scale) {
    // Witness uses MULSS then CVTTSS2SI; retain the explicit single precision
    // rounding and truncation instead of introducing an x87 intermediate.
    const auto product = _mm_mul_ss(_mm_cvtsi32_ss(_mm_setzero_ps(), value),
                                    _mm_set_ss(std::bit_cast<float>(scale)));
    return static_cast<std::byte>(static_cast<unsigned>(_mm_cvttss_si32(product)) & 255u);
}

std::byte NoiseChannel(unsigned draw) {
    // Source subtracts 32 as unsigned, converts to float, then CVTTSS2SI.
    // Underflow is >INT_MAX after scaling: indefinite INT_MIN has low byte 0.
    return draw < 32 ? std::byte{0} : ScaledByte(draw - 32, 0x3f8ccccdu);
}

bool Upload(void* texture, const std::array<std::byte, Xbox360VolumeTextures::BytesPerTexture>& bytes) {
    std::size_t offset = 0;
    for (unsigned level = 0, edge = Xbox360VolumeTextures::Edge;
         level < Xbox360VolumeTextures::Levels; ++level, edge >>= 1) {
        const unsigned rowPitch = edge * 4;
        const unsigned slicePitch = rowPitch * edge;
        if (native::UploadImage(texture, level, bytes.data() + offset, rowPitch, slicePitch) < 0)
            return false;
        offset += std::size_t(slicePitch) * edge;
    }
    return true;
}
}  // namespace

Xbox360VolumeTextures::Xbox360VolumeTextures(std::uint32_t seed)
    : initialSeed_(seed), finalSeed_(seed) {
    // InitD3D fills the complete first volume before beginning the second.
    // AllocVolumeTexture 0x10035b20 zeroes all six mips. Only mip0 is written;
    // the uploaded lower levels intentionally remain zero, including alpha.
    constexpr unsigned baseBytes = Edge * Edge * Edge * 4;
    for (unsigned offset = 0; offset < baseBytes; offset += 4) {
        noise_[offset] = NoiseChannel(DrawByte(finalSeed_));
        noise_[offset + 1] = NoiseChannel(DrawByte(finalSeed_));
        noise_[offset + 2] = NoiseChannel(DrawByte(finalSeed_));
        noise_[offset + 3] = std::byte{255};
    }
    for (unsigned offset = 0; offset < baseBytes; offset += 4) {
        // The normal volume's first stored BGRA channel is deliberately
        // asymmetric: trunc(draw / 3.0f) - 86, with byte wrap, not normalization.
        const auto blue = static_cast<unsigned>(ScaledByte(DrawByte(finalSeed_), 0x3eaaaaabu));
        normal_[offset] = static_cast<std::byte>((blue - 86u) & 255u);
        normal_[offset + 1] = NoiseChannel(DrawByte(finalSeed_));
        normal_[offset + 2] = NoiseChannel(DrawByte(finalSeed_));
        normal_[offset + 3] = std::byte{255};
    }
}

Xbox360VolumeTextures::~Xbox360VolumeTextures() { ResetResources(); }

bool Xbox360VolumeTextures::Prepare(void* device) {
    if (!device) return false;
    if (device_ == device && Ready()) return true;
    const gpu::ImageDesc description{{Edge, Edge}, gpu::Format::BGRA8, Levels,
                                     1, 1, false, false, Edge};
    void* noise = nullptr;
    void* normal = nullptr;
    if (native::CreateImage(device, description, &noise) < 0 ||
        native::CreateImage(device, description, &normal) < 0 ||
        !Upload(noise, noise_) || !Upload(normal, normal_)) {
        if (noise) native::ReleaseObject(noise);
        if (normal) native::ReleaseObject(normal);
        return false;
    }
    ResetResources();
    device_ = device;
    noiseTexture_ = noise;
    normalTexture_ = normal;
    return true;
}

void Xbox360VolumeTextures::ResetResources() {
    if (noiseTexture_) native::ReleaseObject(noiseTexture_);
    if (normalTexture_) native::ReleaseObject(normalTexture_);
    noiseTexture_ = normalTexture_ = device_ = nullptr;
}

}  // namespace nfs::render
