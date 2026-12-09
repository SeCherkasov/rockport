#pragma once

namespace nfs::str::numbers {
class IntegerParser {
public:
    // Flags and result retain the complete legacy word; stop may be null.
    static unsigned Parse(const char* text, const char** stop, int radix,
                          unsigned flags);
    static int Decimal32(const char* text);
};
}  // namespace nfs::str::numbers
