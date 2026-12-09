#pragma once

namespace nfs::file {
struct JdlzEncodingArguments;

// Writes the native JDLZ header, flag planes and compressed byte stream.
// The second incoming word is also the writable remaining-byte count.
class JdlzEncoder {
public:
    static unsigned Encode(const void* source, unsigned bytes, void* destination);
    static unsigned EncodeIncoming(volatile JdlzEncodingArguments& arguments);
};
} // namespace nfs::file
