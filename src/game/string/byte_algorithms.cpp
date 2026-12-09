#include "game/string/byte_string.h"

namespace nfs::str::bytes {
int Compare(const char* left, const char* right) {
    for (;;) {
        const unsigned char a = static_cast<unsigned char>(*left);
        const unsigned char b = static_cast<unsigned char>(*right);
        if (a != b) {
            return a < b ? -1 : 1;
        }
        if (a == 0) {
            return 0;
        }
        ++left;
        ++right;
    }
}

int ComparePrefix(const char* left, const char* right, unsigned count) {
    unsigned span = 0;
    while (span != count) {
        if (left[span++] == '\0') {
            break;
        }
    }
    for (unsigned index = 0; index < span; ++index) {
        const auto a = static_cast<unsigned char>(left[index]);
        const auto b = static_cast<unsigned char>(right[index]);
        if (a != b) {
            return a < b ? -1 : 1;
        }
    }
    return 0;
}

int CompareAsciiNoCase(const char* first, const char* second) {
    for (;;) {
        const unsigned char left = static_cast<unsigned char>(*first++);
        const unsigned char right = static_cast<unsigned char>(*second++);
        if (left == right) {
            if (right == 0) {
                return 0;
            }
            continue;
        }
        const unsigned char folded_left =
            static_cast<unsigned char>(left - 0x41u) < 0x1Au
                ? static_cast<unsigned char>(left + 0x20u)
                : left;
        const unsigned char folded_right =
            static_cast<unsigned char>(right - 0x41u) < 0x1Au
                ? static_cast<unsigned char>(right + 0x20u)
                : right;
        if (folded_left != folded_right) {
            return folded_left < folded_right ? -1 : 1;
        }
    }
}

int CompareAsciiNoCasePrefix(const char* first, const char* second,
                         unsigned count) {
    if (count == 0) {
        return 0;
    }
    const unsigned char* a = reinterpret_cast<const unsigned char*>(first);
    const unsigned char* b = reinterpret_cast<const unsigned char*>(second);
    unsigned char x;
    unsigned char y;
    for (;;) {
        x = *a;
        y = *b;
        if (x == 0 || y == 0) {
            break;
        }
        ++a;
        ++b;
        if (x >= 'A' && x <= 'Z') {
            x = static_cast<unsigned char>(x + 0x20);
        }
        if (y >= 'A' && y <= 'Z') {
            y = static_cast<unsigned char>(y + 0x20);
        }
        if (x != y) {
            return x < y ? -1 : 1;
        }
        if (--count == 0) {
            break;
        }
    }
    if (x == y) {
        return 0;
    }
    return x < y ? -1 : 1;
}

char* Find(const char* text, int character) {
    const unsigned char wanted = static_cast<unsigned char>(character);
    const unsigned char* cursor = reinterpret_cast<const unsigned char*>(text);
    for (;;) {
        if (*cursor == wanted) {
            return const_cast<char*>(reinterpret_cast<const char*>(cursor));
        }
        if (*cursor == 0) {
            return nullptr;
        }
        ++cursor;
    }
}

char* AppendBounded(char* destination, const char* source,
                           unsigned count) {
    if (count == 0u) {
        return destination;
    }
    char* end = destination;
    while (*end != '\0') {
        ++end;
    }
    for (;;) {
        const char byte = *source++;
        if (byte == '\0') {
            *end = '\0';
            return destination;
        }
        *end++ = byte;
        if (--count == 0u) {
            *end = '\0';
            return destination;
        }
    }
}

unsigned SpanUntilAny(const char* text, const char* set) {
    unsigned map[8];
    map[0] = 0u;
    map[1] = 0u;
    map[2] = 0u;
    map[3] = 0u;
    map[4] = 0u;
    map[5] = 0u;
    map[6] = 0u;
    map[7] = 0u;

    for (const unsigned char* member =
             reinterpret_cast<const unsigned char*>(set);
         *member != 0; ++member) {
        map[*member >> 5] |= 1u << (*member & 0x1f);
    }

    unsigned length = 0u;
    for (const unsigned char* cursor =
             reinterpret_cast<const unsigned char*>(text);
         ; ++cursor) {
        const unsigned char byte = *cursor;
        if (byte == 0) {
            break;
        }
        if (((map[byte >> 5] >> (byte & 0x1f)) & 1u) != 0u) {
            break;
        }
        ++length;
    }
    return length;
}

__attribute__((optimize("no-tree-loop-distribute-patterns")))
char* CopyPadded(char* destination, const char* source,
                         unsigned count) {
    char* out = destination;
    unsigned left = count;
    while (left != 0 && *source != '\0') {
        *out = *source;
        ++out;
        ++source;
        --left;
    }
    while (left != 0) {
        *out = '\0';
        ++out;
        --left;
    }
    return destination;
}

char* CopyPaddedTerminated(char* destination, const char* source, unsigned size) {
    CopyPadded(destination, source, size);
    destination[size - 1] = '\0';
    return destination;
}

}  // namespace nfs::str::bytes
