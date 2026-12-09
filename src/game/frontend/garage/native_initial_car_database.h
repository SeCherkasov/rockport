#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace nfs::frontend::native {
struct NativePlayerCarRide;
// CreatePresetCar590A20, including the authored capped performance package.
bool ReadNativePresetCarRide(const std::filesystem::path&,std::string_view,
                            NativePlayerCarRide&,std::string& error);
bool ReadNativePresetCarRide(const std::filesystem::path&,std::uint32_t presetKey,
                            NativePlayerCarRide&,std::string& error);
// Reset (590D40), followed by SnapshotInitialCarChecksum (5AB970). The
// resource root is dist/data; no saved profile contributes to this image.
bool ReadNativeInitialCarImage(const std::filesystem::path& resourceRoot, std::uint32_t& checksum,
                               std::vector<std::uint8_t>& image, std::string& error, unsigned* defaultCar=nullptr);
bool ReadNativeInitialCarChecksum(const std::filesystem::path& resourceRoot,
                                 std::uint32_t& checksum, std::string& error);
}
