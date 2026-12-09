#pragma once

namespace nfs::hash {

// Block checksum including its signed byte count (native 0x0045CA60).
struct Crc32 {
    static unsigned Calculate(const void* block, int count, unsigned seed);
};

}  // namespace nfs::hash
