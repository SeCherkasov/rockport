#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace nfs::file {
// Decode a block from a resource record. On failure keep the previous image.
bool DecodeResourceBlock(std::span<const std::uint8_t> stored,
                         std::vector<std::uint8_t>& image);
}
