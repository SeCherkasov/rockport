#pragma once
#include "game/string/numbers/extended_arithmetic.h"
#include "game/string/numbers/decimal_lexeme.h"

namespace nfs::str::numbers {
class DecimalScanner {
public:
    // The cursor is published before the value, including failed scans.
    static int Scan(GuardedExtendedBinary* out, const char** stopped,
                    const char* text, int scale, int whole, int fraction, int signs);
    static int ScanClassified(GuardedExtendedBinary* out, const char** stopped,
                    const char* text, int scale, int whole, int fraction, int signs,
                    const DecimalClassification& classification);
    static void GatherDigits(GuardedExtendedBinary* out, const char* digits,
                             unsigned count);
};
}  // namespace nfs::str::numbers
