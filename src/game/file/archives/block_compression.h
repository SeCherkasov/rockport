#pragma once

namespace nfs::file {
struct PackedBlockArguments;

// Writes one HUFF, JDLZ or RAWW block, including its native 16-byte header.
// Output storage and overlap behavior remain the caller's responsibility.
class BlockCompressor {
public:
    static unsigned Encode(const void* source, unsigned size, void* destination);
private:
    static unsigned EncodeIncoming(volatile PackedBlockArguments& input);
};
} // namespace nfs::file
