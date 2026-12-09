#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace nfs::render {

// Source: X360Stuff InitD3D 0x10035435..0x10035940. Generation requires an
// explicit snapshot of the game's RNG seed; it never advances global RNG state.
// This owner is inactive until Prepare is explicitly requested by a profile.
class Xbox360VolumeTextures {
public:
    static constexpr unsigned Edge = 32;
    static constexpr unsigned Levels = 6;
    static constexpr std::size_t BytesPerTexture = 0x24924;

    explicit Xbox360VolumeTextures(std::uint32_t seed);
    ~Xbox360VolumeTextures();
    Xbox360VolumeTextures(const Xbox360VolumeTextures&) = delete;
    Xbox360VolumeTextures& operator=(const Xbox360VolumeTextures&) = delete;

    // Transactional: failed preparation preserves any previously ready handles.
    // Release before native device destruction; CPU data survives GPU reset.
    bool Prepare(void* nativeDevice);
    void ResetResources();
    void* NoiseTexture() const { return noiseTexture_; }
    void* NormalTexture() const { return normalTexture_; }
    bool Ready() const { return noiseTexture_ && normalTexture_; }
    std::uint32_t InitialSeed() const { return initialSeed_; }
    std::uint32_t FinalSeed() const { return finalSeed_; }
    const std::array<std::byte, BytesPerTexture>& NoiseBytes() const { return noise_; }
    const std::array<std::byte, BytesPerTexture>& NormalBytes() const { return normal_; }

private:
    std::array<std::byte, BytesPerTexture> noise_{};
    std::array<std::byte, BytesPerTexture> normal_{};
    std::uint32_t initialSeed_, finalSeed_;
    void* device_ = nullptr;
    void* noiseTexture_ = nullptr;
    void* normalTexture_ = nullptr;
};

}  // namespace nfs::render
