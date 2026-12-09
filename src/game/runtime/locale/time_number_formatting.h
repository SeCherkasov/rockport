#pragma once

namespace nfs::runtime {
struct TimeNumberArguments;
struct TimeDigitsArguments;
struct TimeNumberScratch;
struct TimeDigitsScratch;

// Numeric fields of the time formatter. Cursor/count publications remain
// ordered even when their cells overlap the output or the incoming packet.
class TimeNumberFormatting final {
public:
    static unsigned Write(int value, int width, char** cursor,
                          unsigned* remaining, int variable);
    static unsigned WriteUnpadded(int value, char** cursor, unsigned* remaining);
private:
    static unsigned WriteIncoming(volatile TimeNumberScratch&,
                                   volatile TimeNumberArguments&);
    static unsigned WriteDigitsIncoming(volatile TimeDigitsScratch&,
                                         volatile TimeDigitsArguments&);
};
} // namespace nfs::runtime
