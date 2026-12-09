#include "game/string/string.h"
#include "game/string/parameter_byte_maps.h"
#include "core/hook.h"

// 0x0083ABC0 -- parse an integer out of text, the game's way.
//
// A null text answers the fallback untouched. One leading sign or base
// mark is honoured -- '-' negates, '$' switches to sixteen, '+' is
// swallowed -- and '-' wins if both could apply, since it is tested
// first; '$' moves past itself just as '+' does. The digit map preserves the
// original signed-character results. Accumulation is value * base + digit until the
// table answers something at or past the base; the sign multiplies last.

namespace nfs::str {

int ParseInt(const char* text, int fallback) {
    if (text == nullptr) {
        return fallback;
    }
    bool negative = false;
    unsigned base = 10;
    if (*text == '-') {
        ++text;
        negative = true;
    } else if (*text == '$') {
        base = 16;
        ++text;
    } else if (*text == '+') {
        ++text;
    }
    // Unsigned on purpose: a long enough digit string wraps through imul
    // in the original, and signed overflow here would be the compiler's to
    // ruin. Unsigned wraps bit for bit the same.
    unsigned value = 0;
    for (;;) {
        const unsigned digit = parameter_bytes::SignedHexValue(static_cast<signed char>(*text));
        if (digit >= base) {
            break;
        }
        value = value * base + digit;
        ++text;
    }
    return static_cast<int>(negative ? 0u - value : value);
}

}  // namespace nfs::str

NFS_BIND_CODE(0x0083abc0, nfs::str::ParseInt);
NFS_DIAGNOSTIC_CODE(0x0083abc0, nfs::str::ParseInt);
