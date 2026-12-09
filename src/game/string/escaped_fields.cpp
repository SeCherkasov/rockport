#include "game/string/escaped_fields.h"

namespace nfs::str {
namespace {
// The complete unsigned-byte mapping of retail rdata_008C6408. Invalid
// digits contribute 0x80; shifting/truncating is part of percent decoding.
unsigned char HexValue(unsigned char byte) {
    if (byte >= '0' && byte <= '9') return byte - '0';
    if (byte >= 'A' && byte <= 'F') return byte - 'A' + 10;
    if (byte >= 'a' && byte <= 'f') return byte - 'a' + 10;
    return 0x80;
}
unsigned char DecodePair(unsigned char high, unsigned char low) {
    return static_cast<unsigned char>(
        static_cast<unsigned char>(HexValue(high) << 4) | HexValue(low));
}

__attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
int ReadFallback(const char* source, char* destination, int capacity) {
    if (source == nullptr) return -1;
    if (destination == nullptr) {
        int length = 0;
        while (source[length] != '\0') {
            ++length;
            asm("" : "+r"(source));
        }
        return length;
    }
    int taken = 1;
    char* out = destination;
    while (taken < capacity) {
        const char one = *source;
        if (one == '\0') break;
        *out++ = one;
        ++source;
        ++taken;
    }
    *out = '\0';
    return taken - 1;
}
} // namespace

// Retail 0x83B110: malformed percent pairs are accepted, not validated.
unsigned ReadEscapedQuad(const char* text, unsigned fallback) {
    if (text == nullptr) return fallback;
    const auto* here = reinterpret_cast<const unsigned char*>(text);
    if (*here <= 0x20u) return fallback;
    unsigned value = 0;
    for (unsigned slot = 0; slot < 4; ++slot) {
        unsigned char one = *here++;
        if (one < 0x20u) {
            --here;
            one = 0x20u;
        } else if (one == '%') {
            const unsigned char high = here[0];
            const unsigned char low = here[1];
            one = DecodePair(high, low);
            here += 2;
        }
        value = (value << 8) | one;
    }
    return value;
}

EscapedFields::Selection EscapedFields::Select(int index) const {
    const auto* here = reinterpret_cast<const unsigned char*>(text_);
    if (here == nullptr) return {nullptr, 0, 0};
    for (int remaining = index; remaining > 0; --remaining) {
        const bool quoted = *here == '"';
        const unsigned char minimum = quoted ? 0x20u : 0x21u;
        const unsigned char stop = quoted ? '"' : static_cast<unsigned char>(separator_);
        if (quoted) ++here;
        while (*here != stop && *here >= minimum) ++here;
        if (*here == '"' && stop == '"') ++here;
        // Compare the sign-extended byte against the complete int argument.
        if (static_cast<int>(static_cast<signed char>(*here)) != separator_)
            return {nullptr, 0, 0};
        ++here;
    }
    const bool quoted = *here == '"';
    const unsigned char minimum = quoted ? 0x20u : 0x21u;
    const unsigned char stop = quoted ? '"' : static_cast<unsigned char>(separator_);
    if (quoted) ++here;
    return {here, minimum, stop};
}

int EscapedFields::Selection::Count() const {
    const unsigned char* here = cursor;
    int length = 0;
    if (*here == stop) return length;
    for (;;) {
        const unsigned char one = *here;
        if (one < minimum) break;
        // Retail 0x83C140 has no %% special case on this path.
        if (one == '%' && here[1] >= 0x20u && here[2] >= 0x20u) here += 2;
        const unsigned char next = here[1];
        ++length;
        ++here;
        if (next == stop) break;
    }
    return length;
}

__attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
int EscapedFields::Selection::CopyTo(char* destination, int capacity) const {
    if (capacity < 1) return -1;
    const unsigned char* here = cursor;
    auto* out = reinterpret_cast<unsigned char*>(destination);
    int taken = 1;
    while (taken < capacity) {
        const unsigned char one = *here;
        if (one == stop || one < minimum) break;
        if (one == '%') {
            const unsigned char next = here[1];
            if (next == '%') {
                *out++ = one;
                here += 2;
            } else if (next < 0x20u || here[2] < 0x20u) {
                *out++ = one;
                ++here;
            } else {
                // Read both encoded bytes before publishing, even when the
                // destination overlaps the source text.
                const unsigned char high = next;
                const unsigned char low = here[2];
                *out++ = DecodePair(high, low);
                here += 3;
            }
        } else {
            *out++ = one;
            ++here;
        }
        ++taken;
    }
    *out = 0;
    return taken - 1;
}

int EscapedFields::Read(int index, char* destination, int capacity,
                        const char* fallback) const {
    const Selection field = Select(index);
    if (field.cursor == nullptr) return ReadFallback(fallback, destination, capacity);
    if (destination == nullptr) return field.Count();
    return field.CopyTo(destination, capacity);
}
} // namespace nfs::str
