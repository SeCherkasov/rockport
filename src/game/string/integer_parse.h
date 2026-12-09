#pragma once

namespace nfs::str {
// Shared decimal/hex conversion with 32-bit integer wraparound.
inline int IntegerFromText(const char* text) {
    const signed char* here = reinterpret_cast<const signed char*>(text);
    const signed char lead = here[0];

    if (lead == '0' && here[1] == 'x') {
        here += 2;
        signed char c = *here;
        unsigned value = 0;
        while (c != 0) {
            int digit;
            if (c >= '0' && c <= '9') {
                digit = c - '0';
            } else {
                if (c >= 'a' && c <= 'z') {
                    c = static_cast<signed char>(c & 0x5f);
                }
                if (c < 'A' || c > 'F') {
                    return value;
                }
                digit = c - 0x37;
            }
            value = value * 16 + digit;
            c = here[1];
            ++here;
        }
        return value;
    }

    bool negative = false;
    if (lead == '-') {
        negative = true;
        ++here;
    } else if (lead == '+') {
        ++here;
    }
    unsigned value = 0;
    signed char c = *here;
    while (c != 0) {
        if (c < '0' || c > '9') {
            break;
        }
        value = value * 10 + (c - '0');
        ++here;
        c = *here;
    }
    return static_cast<int>(negative ? 0u - value : value);
}

} // namespace nfs::str
