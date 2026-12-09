#pragma once

namespace nfs::net {

// Read a borrowed parameter value, or the fallback when the value is null.
// A null destination selects measurement; no source bytes are retained.
class ParameterValueReader {
public:
    // Decode the protocol flag letters, stopping at the first unrecognized byte.
    // A null value returns the full fallback word.
    static unsigned ParseFlagMask(const char* text, unsigned fallback);
    // Unsigned text conversion; keep the complete parser result and optional stop cursor.
    static unsigned ParseUnsigned32(const char* text, const char** stop, int radix);
    // Signed decimal or dollar-prefixed hexadecimal, wrapping at 64 bits.
    static long long ParseInteger64(const char* text, int fallback)
        __attribute__((force_align_arg_pointer));
    // Keep the complete accepted x87 expression inside this operation.
    static float ParseFloat(const char* text, float fallback)
        __attribute__((force_align_arg_pointer));
    __attribute__((optimize("no-tree-loop-distribute-patterns")))
    static int Read(const char* value, char* destination, int capacity,
                    const char* fallback);
};

}  // namespace nfs::net
