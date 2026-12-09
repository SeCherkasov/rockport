#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace nfs::render {

// Native owners of the PC solid records; serialized pointer words stay opaque.
struct SolidMesh {
    std::array<std::uint8_t, 0x68> record{};
    std::array<float, 3> minimum{}, maximum{};
    std::array<std::uint8_t, 5> textureSlots{};
    std::uint8_t lightmapSlot = 0xff;
    std::uint32_t shaderIndex = 0, flags = 0;
    std::uint32_t authoredVertexCount = 0, triangleCount = 0;
    std::uint32_t indexOffset = 0, indexCount = 0;
    std::size_t vertexBuffer = 0;
    std::string materialName;
};

struct SolidModel {
    std::uint32_t key = 0;
    std::uint16_t flags = 0;
    std::int16_t unk_14 = 0;
    float lodSpan = 0;
    std::string name;
    std::array<float, 3> minimum{}, maximum{};
    std::array<float, 16> transform{};
    std::vector<std::uint32_t> textureKeys, lightmapKeys;
    std::vector<SolidMesh> meshes;
    std::vector<std::uint16_t> indices;
    // Consecutive elements with the same shader share one original buffer.
    std::vector<std::vector<std::uint8_t>> vertexBuffers;
    std::vector<std::array<std::uint8_t, 80>> markers;
};

class SolidArchive final {
public:
    // Appends atomically. Alignment follows offsets in the decoded bChunk run,
    // independently of the host allocation address (0x5070e0 / 0x6e3ee0).
    bool Load(const std::filesystem::path& path, std::string& error);
    // Bundle bytes remain borrowed only while parsing; selected models own
    // their geometry. An empty key list retains the complete archive.
    bool RegisterBundle(std::span<const std::uint8_t> bytes, std::string& error,
                        std::span<const std::uint32_t> selectedKeys = {});
    bool RegisterList(std::span<const std::uint8_t> payload,
                      std::size_t payloadFileOffset, std::string& error);
    std::span<const SolidModel> Models() const { return models_; }
    const SolidModel* Find(std::uint32_t key) const;
    const SolidModel* Find(std::string_view name) const;
private:
    std::vector<SolidModel> models_;
};

}  // namespace nfs::render
