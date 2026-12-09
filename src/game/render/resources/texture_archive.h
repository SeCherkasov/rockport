#pragma once

#include "platform/render_gpu.h"

#include <array>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>
#include <unordered_map>

namespace nfs::render {

struct TextureUvAnimation {
    std::int8_t kind = 0;
    std::int16_t period = 0;
    std::array<std::int16_t, 2> speed{}, offset{};
};

// Host pointers never enter the packed, 124-byte PC texture records.
struct TextureAsset {
    std::uint32_t key = 0;
    std::uint32_t effectKey = 0;
    std::string name;
    unsigned width = 0, height = 0, levels = 0;
    std::uint8_t addressMode = 0, alphaTest = 0, blendType = 0, surfaceFlags = 0;
    std::uint8_t sortPriority = 0, sortMode = 0;
    TextureUvAnimation uvAnimation;
    bool retainTopLevels = false;
    platform::render::gpu::Format format{};
    std::vector<unsigned char> pixels;
};

// Owns decoded authored texture data and native graphics handles. Destroy or
// ReleaseImages before destroying the graphics device. Load appends a complete
// pack atomically; Find resolves the most recently loaded matching key.
class TextureArchive final {
public:
    TextureArchive() = default;
    ~TextureArchive();
    TextureArchive(TextureArchive&&) noexcept = default;
    TextureArchive(const TextureArchive&) = delete;
    TextureArchive& operator=(const TextureArchive&) = delete;

    bool Load(const std::filesystem::path& path, std::string& error,
              std::optional<std::uint32_t> selectedKey = std::nullopt);
    // An empty filter loads the entire pack. Other filters append available matches in archive order.
    bool LoadMatching(const std::filesystem::path&,std::span<const std::uint32_t> keys,std::string& error);
    // Deep-copy decoded CPU records in archive order. Device/image ownership
    // stays local: no graphics handles are imported from the source.
    bool AppendDecoded(const TextureArchive& source,std::string& error);
    // Payload of one 0xb3300000 chunk, dispatched by the resource owner.
    bool RegisterPack(std::span<const std::uint8_t> payload, std::string& error,
                      std::size_t payloadFileOffset = 8);
    const TextureAsset* Find(std::uint32_t key) const;
    std::span<const TextureAsset> Textures() const { return textures_; }
    bool Upload(void* device, std::string& error, unsigned dropTopLevels = 0,
                const std::function<bool()>& loadingFrame = {});
    // Stream a requested texture on the device already bound by Upload.
    bool EnsureImage(std::uint32_t key, std::string& error);
    bool EnsureImage(void* device, std::uint32_t key, std::string& error);
    void* Image(std::uint32_t key) const;
    // Transfer a resident pack in its original archive order, including GPU ownership.
    void TakeRange(TextureArchive& source,std::size_t first,std::size_t count);
    void UnloadAfter(std::size_t retained);
    void ReleaseImages();

private:
    bool UploadImages(void* device, std::string& error, std::optional<std::size_t> selected, unsigned dropTopLevels = 0,
                      const std::function<bool()>& loadingFrame = {});
    void Append(std::vector<TextureAsset>&& added);
    std::vector<TextureAsset> textures_;
    std::vector<void*> images_;
    std::unordered_map<std::uint32_t,std::size_t> latest_;
    void* device_ = nullptr;
};

}  // namespace nfs::render
