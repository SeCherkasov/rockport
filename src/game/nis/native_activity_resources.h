#pragma once

#include "game/file/archives/resource_bundle.h"
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace nfs::nis {
struct ActivityPlayback;
struct ActivityStep;
struct NativeActivityResourceChunk {
    std::size_t file{};
    std::uint32_t kind{};
    std::size_t offset{}, size{};
};
struct NativeActivitySceneDefinition {
    std::int32_t mode{}, firstFrame{}, lastFrame{};
    NativeActivityResourceChunk source;
};
// Owns the files selected by the retail scene directory. Serialized pointers
// remain offsets; loading a bank does not create an animation or finish a NIS.
class NativeActivityResources {
public:
    bool Load(const std::filesystem::path& dataRoot,
              std::span<const std::uint8_t> directoryBundle,
              std::string_view sceneName, std::string& error);
    std::uint32_t SceneKey() const { return sceneKey_; }
    std::span<const std::string> Files() const { return names_; }
    std::span<const NativeActivityResourceChunk> Chunks() const { return chunks_; }
    const NativeActivitySceneDefinition& Definition() const { return definition_; }
    std::span<const std::uint8_t> Bytes(const NativeActivityResourceChunk&) const;
    // The scene/ICE owner supplies the genuine playback and completion cells.
    // This boundary never substitutes elapsed time for their state.
    bool Update(ActivityPlayback&, ActivityStep&, std::string& error) const;
private:
    std::uint32_t sceneKey_{};
    std::vector<std::string> names_;
    std::vector<file::ResourceBundle> files_;
    std::vector<NativeActivityResourceChunk> chunks_;
    NativeActivitySceneDefinition definition_;
};
}
