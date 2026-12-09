#pragma once

#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "game/frontend/packages/native_package.h"

namespace nfs::frontend::native {

// A resident, unmodified FNG image. File offsets remain 32-bit; pointers
// into the image and its owner use the host's native address width.
struct NativePackageImage {
    std::vector<std::uint8_t> bytes;
    std::string name;
    std::uint32_t hash = 0;

    std::span<const std::uint8_t> Data() const { return bytes; }
};

class NativePackageRegistry {
public:
    static constexpr std::uint32_t RawChunk = 0x30203;
    static constexpr std::uint32_t CompressedChunk = 0x30210;
    static std::uint32_t NameHash(std::string_view name);

    // payload excludes the eight-byte bChunk header. Compressed chunks carry
    // a name hash before the ordinary game block-compression header.
    bool Register(std::uint32_t kind, std::span<const std::uint8_t> payload,
                  std::string& error);
    const NativePackageImage* Find(std::string_view path) const;
    std::span<const NativePackageImage> Packages() const { return packages_; }
    // Resolve serialized LibL dependencies first, then construct native
    // objects. Returned packages remain at stable addresses until Clear().
    NativePackage* Materialize(std::string_view path, std::string& error);
    std::size_t MaterializedCount() const { return materialized_.size(); }
    void Clear() { materialized_.clear(); packages_.clear(); }

private:
    NativePackage* MaterializeImage(const NativePackageImage& image,
                                    std::vector<std::uint32_t>& visiting,
                                    std::string& error);
    std::vector<NativePackageImage> packages_;
    std::unordered_map<std::uint32_t, std::unique_ptr<NativePackage>> materialized_;
};

} // namespace nfs::frontend::native
