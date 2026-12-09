#include "game/net/parameters/parameter_value_reader.h"
#include "game/string/parameter_byte_maps.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::net {
namespace {

struct FallbackValue {
    const char* source;

    __attribute__((optimize("no-tree-loop-distribute-patterns")))
    int Measure() {
        int length = 0;
        while (*source != 0) {
            ++source;
            ++length;
            // Retain the original barrier against a substituted strlen call.
            __asm__("" : "+r"(source));
        }
        return length;
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns")))
    int Copy(char* destination, int capacity) {
        int taken = 1;
        if (capacity > taken) {
            for (;;) {
                const char c = *source;
                if (c == 0) {
                    break;
                }
                *destination = c;
                ++destination;
                ++source;
                ++taken;
                if (taken >= capacity) {
                    break;
                }
            }
        }
        *destination = '\0';
        return taken - 1;
    }
};

// The source remains borrowed throughout emission, including when it overlaps
// the destination. Only the current cursor and the quote-dependent stop persist.
struct EncodedValue {
    const unsigned char* source;
    unsigned char stop = ' ';

    explicit EncodedValue(const char* value)
        : source(reinterpret_cast<const unsigned char*>(value)) {
        if (*source == '"') {
            stop = '"';
            ++source;
        }
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns")))
    int Measure() {
        if (*source == stop) {
            return 0;
        }
        int length = 0;
        for (;;) {
            const unsigned char c = *source;
            if (c < ' ') {
                return length;
            }
            if (c == '%' && source[1] >= ' ' && source[2] >= ' ') {
                source += 2;
            }
            const unsigned char next = source[1];
            ++length;
            ++source;
            if (next == stop) {
                return length;
            }
        }
    }

    // Measurement deliberately has a different percent walk: it consumes three
    // bytes for a printable percent triplet, while this emits %% as one percent.
    void CopyCharacter(unsigned char c, char*& out, const unsigned char* hex) {
        if (c == '%') {
            const unsigned char first = source[1];
            if (first == c) {
                *out = static_cast<char>(c);
                ++out;
                source += 2;
            } else if (first < ' ') {
                *out = static_cast<char>(c);
                ++out;
                ++source;
            } else {
                const unsigned char second = source[2];
                if (second < ' ') {
                    *out = static_cast<char>(c);
                    ++out;
                    ++source;
                } else {
                    const unsigned char high =
                        static_cast<unsigned char>(hex[first] << 4);
                    *out = static_cast<char>(high | hex[second]);
                    ++out;
                    source += 3;
                }
            }
        } else {
            *out = static_cast<char>(c);
            ++out;
            ++source;
        }
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns")))
    int Copy(char* destination, int capacity) {
        if (capacity < 1) {
            return -1;
        }
        const unsigned char* const hex = ::nfs::str::parameter_bytes::HexValues();
        char* out = destination;
        int taken = 1;
        if (capacity > taken) {
            for (;;) {
                const unsigned char c = *source;
                if (c == stop) {
                    break;
                }
                if (c < ' ') {
                    break;
                }
                CopyCharacter(c, out, hex);
                ++taken;
                if (taken >= capacity) {
                    break;
                }
            }
        }
        *out = '\0';
        return taken - 1;
    }
};

}  // namespace

// 0x0083AD80. Fold a string into a bit mask through the code table at
// 0x008C6630: '@'..'Z' answer 0..26, '0'..'3' answer 27..30 and '-' answers
// 31; everything else answers -1 and stops the walk. A null string answers
// the fallback, an empty first character answers zero. The flag map also
// preserves the signed-character results for bytes above 0x7f.
unsigned ParameterValueReader::ParseFlagMask(const char* text, unsigned fallback) {
    if (text == nullptr) {
        return fallback;
    }
    int code = ::nfs::str::parameter_bytes::SignedFlagValue(static_cast<signed char>(*text));
    if (code < 0) {
        return 0u;
    }
    unsigned mask = 0u;
    for (;;) {
        mask |= 1u << (static_cast<unsigned>(code) & 0x1fu);
        ++text;
        code = ::nfs::str::parameter_bytes::SignedFlagValue(static_cast<signed char>(*text));
        if (code < 0) {
            return mask;
        }
    }
}

// 0x0083AC30. The sixty-four bit sibling of nfs::str::ParseInt (0x0083ABC0):
// one leading sign and one leading '$' for base sixteen, then digits from the
// signed-character map until one of them reaches the base. A null text
// answers the fallback.
//
// Unlike its thirty-two bit sibling the sign and the base mark are not
// exclusive here: "-$ff" is two hundred and fifty-five below zero. The
// accumulation is unsigned so that a long enough digit string wraps the way the
// original's _allmul at 0x007C5F30 wraps, and the sign multiplies last.
long long ParameterValueReader::ParseInteger64(const char* text, int fallback) {
    if (text == nullptr) {
        return fallback;
    }

    int sign = 1;
    if (*text == '+') {
        ++text;
    } else if (*text == '-') {
        sign = -1;
        ++text;
    }

    unsigned base = 10u;
    if (*text == '$') {
        ++text;
        base = 16u;
    }

    unsigned long long value = 0u;
    for (;;) {
        const unsigned digit = ::nfs::str::parameter_bytes::SignedHexValue(static_cast<signed char>(*text));
        if (digit >= base) {
            break;
        }
        value = value * base + digit;
        ++text;
    }

    return static_cast<long long>(
        value * static_cast<unsigned long long>(static_cast<long long>(sign)));
}

// 0x0083C050. Read a float out of text: one sign, an integer part, and a
// fraction whose scale grows by ten per digit. A null text answers the
// fallback. Both digit runs stop at the first character outside '0'..'9',
// compared signed.
//
// The three parts are combined the way the original combines them -- fraction
// over scale first, the integer part added, the sign multiplied last -- so that
// the rounding falls in the same places. Every step is on the x87 stack in the
// original and stays there here.
float ParameterValueReader::ParseFloat(const char* text, float fallback) {
    float sign = 1.0f;
    if (text == nullptr) {
        return fallback;
    }

    if (*text == '+') {
        ++text;
    } else if (*text == '-') {
        sign = -1.0f;
        ++text;
    }

    int whole = 0;
    int fraction = 0;
    int scale = 1;

    signed char c = static_cast<signed char>(*text);
    if (c >= '0') {
        while (c <= '9') {
            whole = whole * 10 + (c & 0xf);
            ++text;
            c = static_cast<signed char>(*text);
            if (c < '0') {
                break;
            }
        }
    }

    if (*text == '.') {
        ++text;
        c = static_cast<signed char>(*text);
        if (c >= '0') {
            while (c <= '9') {
                fraction = fraction * 10 + (c & 0xf);
                ++text;
                scale *= 10;
                c = static_cast<signed char>(*text);
                if (c < '0') {
                    break;
                }
            }
        }
    }

    return sign * (static_cast<float>(fraction) / static_cast<float>(scale) +
                   static_cast<float>(whole));
}

int ParameterValueReader::Read(const char* value, char* destination, int capacity,
                                const char* fallback) {
    if (value == nullptr) {
        if (fallback == nullptr) return -1;
        FallbackValue source{fallback};
        if (destination == nullptr) return source.Measure();
        return source.Copy(destination, capacity);
    }
    EncodedValue source{value};
    if (destination == nullptr) return source.Measure();
    return source.Copy(destination, capacity);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083b210, nfs::net::ParameterValueReader::Read);
NFS_DIAGNOSTIC_CODE(0x0083b210, nfs::net::ParameterValueReader::Read);

NFS_BIND_CODE(0x0083ac30, nfs::net::ParameterValueReader::ParseInteger64);
NFS_DIAGNOSTIC_CODE(0x0083ac30, nfs::net::ParameterValueReader::ParseInteger64);
NFS_BIND_CODE(0x0083c050, nfs::net::ParameterValueReader::ParseFloat);
NFS_DIAGNOSTIC_CODE(0x0083c050, nfs::net::ParameterValueReader::ParseFloat);

NFS_BIND_CODE(0x0083ad80, nfs::net::ParameterValueReader::ParseFlagMask);
NFS_DIAGNOSTIC_CODE(0x0083ad80, nfs::net::ParameterValueReader::ParseFlagMask);
