#include "game/string/byte_string.h"

namespace nfs::str::bytes {
// 0x0083A630: check the remaining capacity before each source read.
int CopyTerminated(char* destination, int capacity, const char* source) {
    int copied = 0;
    if (capacity <= 0) {
        return copied;
    }
    while (copied < capacity - 1) {
        const char byte = source[copied];
        if (byte == '\0') {
            break;
        }
        destination[copied++] = byte;
    }
    destination[copied] = '\0';
    return copied;
}

namespace {
using CopyWord = unsigned __attribute__((may_alias));
using CopyHalf = unsigned short __attribute__((may_alias));
}

// 0x007D0BD0: read each aligned source word before any output store;
// write exactly through the first terminator, with no padding.
__attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
char* Copy(char* destination, const char* source) {
    char* out = destination;
    while ((reinterpret_cast<unsigned>(source) & 3u) != 0) {
        const char byte = *source;
        ++source;
        if (byte == '\0') {
            *out = byte;
            return destination;
        }
        *out = byte;
        ++out;
        __asm__("" : "+r"(source), "+r"(out));
    }
    for (;;) {
        const unsigned word = *reinterpret_cast<const CopyWord*>(source);
        source += 4;
        if ((word & 0xffu) == 0u) {
            *out = static_cast<char>(word);
            return destination;
        }
        if ((word & 0xff00u) == 0u) {
            *reinterpret_cast<CopyHalf*>(out) =
                static_cast<unsigned short>(word);
            return destination;
        }
        if ((word & 0xff0000u) == 0u) {
            *reinterpret_cast<CopyHalf*>(out) =
                static_cast<unsigned short>(word);
            out[2] = '\0';
            return destination;
        }
        *reinterpret_cast<CopyWord*>(out) = word;
        if ((word & 0xff000000u) == 0u) {
            return destination;
        }
        out += 4;
        __asm__("" : "+r"(source), "+r"(out));
    }
}

// 0x007D0BE0: the destination may already contain a nonempty prefix.
__attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
char* Append(char* destination, const char* source) {
    char* out = destination;
    while (*out != '\0') {
        ++out;
        __asm__("" : "+r"(out));
    }
    while ((*out = *source) != '\0') {
        ++out;
        ++source;
        __asm__("" : "+r"(source));
    }
    return destination;
}

// 0x007D0CD0: retain the game's 32-bit length reply.
unsigned Length(const char* text) {
    const char* cursor = text;
    while (*cursor != '\0') {
        ++cursor;
    }
    return static_cast<unsigned>(cursor - text);
}
// Both original copies test the bound before reading the next byte.
unsigned LengthBounded(const char* text, unsigned limit) {
    unsigned left = limit;
    while (left-- != 0 && *text != '\0') {
        ++text;
    }
    return limit - left - 1;
}

}  // namespace nfs::str::bytes
