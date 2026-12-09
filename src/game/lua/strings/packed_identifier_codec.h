#pragma once

namespace nfs::lua {

// Five-bit identifier format used by packed table keys. No buffer bound is
// encoded in the stream; callers retain the original storage-size policy.
class PackedIdentifierCodec final {
public:
    static int Encode(const char* text, unsigned char* output);
    static int Decode(const unsigned char* input, unsigned char* output);
    static int __attribute__((noipa)) EncodeIncoming(
        const char* text, unsigned char* volatile& outputCell);
};

}  // namespace nfs::lua
