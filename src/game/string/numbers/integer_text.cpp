#include "game/string/numbers/integer_text.h"
#include "core/hook.h"

namespace nfs::str::numbers {
namespace {
void Write(unsigned value, char* buffer, unsigned radix, int negative) {
    char* cursor = buffer;
    if (negative != 0) {
        *cursor = '-';
        ++cursor;
        value = 0u - value;
    }
    char* first = cursor;
    do {
        const unsigned digit = static_cast<unsigned>(value % radix);
        value /= radix;
        *cursor = static_cast<char>(digit > 9u ? digit + 0x57u : digit + '0');
        ++cursor;
    } while (value > 0);
    *cursor = '\0';
    --cursor;
    // Even a one-digit value performs the original final self-swap.
    do {
        const char held = *cursor;
        *cursor = *first;
        *first = held;
        --cursor;
        ++first;
    } while (first < cursor);
}
}  // namespace

char* FormatSigned(int value, char* buffer, unsigned radix) {
    Write(static_cast<unsigned>(value), buffer, radix, radix == 10u && value < 0);
    return buffer;
}
}  // namespace nfs::str::numbers

NFS_DIAGNOSTIC_CODE(0x007df150, nfs::str::numbers::FormatSigned);
