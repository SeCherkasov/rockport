#include "game/frontend/packages/native_package_registry.h"

#include "game/file/archives/resource_block.h"

#include <algorithm>
#include <utility>

namespace nfs::frontend::native {
namespace {
std::uint32_t Word(std::span<const std::uint8_t> bytes, std::size_t offset) {
    return std::uint32_t(bytes[offset]) | (std::uint32_t(bytes[offset + 1]) << 8) |
           (std::uint32_t(bytes[offset + 2]) << 16) |
           (std::uint32_t(bytes[offset + 3]) << 24);
}

bool ReadHeader(NativePackageImage& image, std::string& error) {
    const auto bytes = image.Data();
    // PackageReader::ReadHeader (0x005BC710): FEne, PkHd, version and the
    // inline package name at +0x28. Nothing here relocates file words.
    if (bytes.size() < 0x29 || Word(bytes, 0) != 0xe76e4546u ||
        Word(bytes, 8) != 0x64486b50u || Word(bytes, 0x10) < 0x20000u) {
        error = "invalid FNG package header";
        return false;
    }
    const std::size_t outerSize = Word(bytes, 4);
    if (outerSize > bytes.size() - 8) {
        error = "truncated FNG package";
        return false;
    }
    const std::size_t end = outerSize + 8;
    const std::size_t headerSize = Word(bytes, 0xc);
    if (end < 0x29 || headerSize < 0x19 || headerSize > end - 0x10) {
        error = "truncated FNG PkHd chunk";
        return false;
    }
    const std::size_t nameSize = Word(bytes, 0x20);
    if (nameSize == 0 || nameSize > headerSize - 0x18) {
        error = "invalid FNG package name range";
        return false;
    }
    const auto nameStart = bytes.begin() + 0x28;
    const auto nameEnd = std::find(nameStart, nameStart + nameSize, 0);
    if (nameEnd == nameStart || nameEnd == nameStart + nameSize) {
        error = "unterminated FNG package name";
        return false;
    }
    // Check all immediate file chunks before publishing a resident image.
    for (std::size_t offset = 8; offset < end;) {
        if (end - offset < 8 || Word(bytes, offset + 4) > end - offset - 8) {
            error = "invalid FNG child chunk range";
            return false;
        }
        offset += 8 + Word(bytes, offset + 4);
    }
    image.name.assign(nameStart, nameEnd);
    image.hash = NativePackageRegistry::NameHash(image.name);
    return true;
}
} // namespace

std::uint32_t NativePackageRegistry::NameHash(std::string_view name) {
    // Same zero-extended byte fold as HashUpperUnsigned (0x005AF1C0).
    std::uint32_t result = 0xffffffffu;
    for (unsigned char byte : name) {
        if (byte >= 'a' && byte <= 'z') byte -= 'a' - 'A';
        result = result * 33u + byte;
    }
    return result;
}

bool NativePackageRegistry::Register(std::uint32_t kind,
                                     std::span<const std::uint8_t> payload,
                                     std::string& error) {
    NativePackageImage image;
    std::uint32_t expectedHash = 0;
    if (kind == RawChunk) {
        image.bytes.assign(payload.begin(), payload.end());
    } else if (kind == CompressedChunk) {
        if (payload.size() < 4) {
            error = "truncated compressed FNG name hash";
            return false;
        }
        expectedHash = Word(payload, 0);
        // FEPackageManager::Image decodes the block at chunk+0xC.
        if (!file::DecodeResourceBlock(payload.subspan(4), image.bytes)) {
            error = "FNG block decompression failed";
            return false;
        }
    } else {
        error = "unsupported FNG bChunk kind";
        return false;
    }
    if (!ReadHeader(image, error)) return false;
    if (kind == CompressedChunk && image.hash != expectedHash) {
        error = "compressed FNG name hash mismatch";
        return false;
    }
    for (const auto& current : packages_) {
        if (current.hash == image.hash) {
            if (current.name == image.name && current.bytes == image.bytes) return true;
            error = "conflicting resident FNG package hash";
            return false;
        }
    }
    packages_.push_back(std::move(image));
    return true;
}

const NativePackageImage* NativePackageRegistry::Find(std::string_view path) const {
    const auto slash = path.find_last_of('\\');
    const auto name = slash == std::string_view::npos ? path : path.substr(slash + 1);
    const auto hash = NameHash(name);
    for (const auto& package : packages_) {
        if (package.hash == hash) return &package;
    }
    return nullptr;
}

NativePackage* NativePackageRegistry::Materialize(std::string_view path,
                                                std::string& error) {
    error.clear();
    const auto* image = Find(path);
    if (image == nullptr) {
        error = "missing resident FNG package: " + std::string(path);
        return nullptr;
    }
    std::vector<std::uint32_t> visiting;
    return MaterializeImage(*image, visiting, error);
}

NativePackage* NativePackageRegistry::MaterializeImage(
    const NativePackageImage& image, std::vector<std::uint32_t>& visiting,
    std::string& error) {
    if (auto found = materialized_.find(image.hash); found != materialized_.end())
        return found->second.get();
    if (std::find(visiting.begin(), visiting.end(), image.hash) != visiting.end()) {
        error = "cyclic FNG library dependency: " + image.name;
        return nullptr;
    }
    visiting.push_back(image.hash);
    std::vector<std::string> names;
    if (!NativePackage::ReadLibraries(image.Data(), names, error)) return nullptr;
    for (const auto& name : names) {
        const auto* dependency = Find(name);
        if (dependency == nullptr) {
            error = "missing FNG library " + name + " required by " + image.name;
            return nullptr;
        }
        if (MaterializeImage(*dependency, visiting, error) == nullptr) return nullptr;
    }
    // FEngine's library lookup is global: include only packages actually
    // materialized, including transitive dependencies, never image-only rows.
    std::vector<const NativePackage*> libraries;
    libraries.reserve(materialized_.size());
    for (const auto& [hash, package] : materialized_) libraries.push_back(package.get());
    auto package = std::make_unique<NativePackage>();
    if (!package->Read(image.Data(), error, libraries)) {
        error = image.name + ": " + error;
        return nullptr;
    }
    auto* result = package.get();
    materialized_.emplace(image.hash, std::move(package));
    visiting.pop_back();
    return result;
}

} // namespace nfs::frontend::native
