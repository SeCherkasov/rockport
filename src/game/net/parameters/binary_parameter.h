#pragma once

namespace nfs::net {

// Byte and word encodings in borrowed parameter text.
class BinaryParameter {
public:
    // Encode set bits as table letters, retaining the signed shift semantics.
    static int WriteFlagLetters(char* text, int capacity, const char* name,
                                int flags)
        __attribute__((force_align_arg_pointer));
    // Encode one unsigned word as four most-significant-first bytes, using
    // percent escapes from the word character class. Full length or -1.
    static int WriteEscapedWord(char* text, int capacity, const char* name,
                                unsigned value)
        __attribute__((optimize("no-tree-loop-distribute-patterns")));
    static int WriteHex(char* text, int capacity, const char* name,
                        const unsigned char* bytes, int count);
    static int WriteSevenBit(char* text, int capacity, const char* name,
                             const unsigned char* bytes, int count);
    // A null destination measures the encoded run without writing bytes.
    static int Read(const char* text, unsigned char* destination, int capacity);
};

}  // namespace nfs::net
