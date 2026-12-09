#pragma once

namespace nfs::file {
class FileChecksums {
public:
    // The directory format seeds CRC from the first four bytes, big endian.
    static int Directory(const void* data, int bytes);
    // Streaming cache copies carry a 16-bit seed between blocks.
    static unsigned Accumulate(const unsigned char* data, int bytes, unsigned seed);
};
}  // namespace nfs::file
