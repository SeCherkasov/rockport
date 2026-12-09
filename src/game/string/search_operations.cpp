#include "game/string/search_operations.h"
#include "game/string/string.h"
#include "core/fill.h"
#include "core/opaque.h"

namespace nfs::str {
const char* FindSubstring(const char* text, const char* pattern) {
    unsigned length = 0u;
    if (pattern != nullptr && pattern[0] != '\0') {
        length = ::nfs::TextLength(pattern);
    }
    const char* cursor = text;
    if (*cursor == '\0') {
        return nullptr;
    }
    const char first = *::nfs::Opaque(pattern);
    do {
        if (*cursor == first &&
            CompareN(cursor, pattern, static_cast<int>(length)) == 0) {
            return cursor;
        }
        ++cursor;
    } while (*cursor != '\0');
    return nullptr;
}

char* FindSubstringIgnoringCase(char* haystack, const char* needle) {
    int length = 0;
    if (needle != nullptr && *needle != '\0') {
        length = static_cast<int>(::nfs::TextLength(needle));
    }
    char* cursor = haystack;
    if (*cursor == '\0') {
        return nullptr;
    }
    do {
        if (CompareNoCaseN(cursor, needle, length) == 0) {
            return cursor;
        }
        ++cursor;
    } while (*cursor != '\0');
    return nullptr;
}

namespace bytes {
char* FindLast(const char* text, int value) {
    const char wanted = static_cast<char>(value);
    const char* found = nullptr;
    const char* cursor = text;
    for (;;) {
        const char here = *cursor;
        if (here == wanted) {
            found = cursor;
        }
        if (here == '\0') {
            break;
        }
        ++cursor;
    }
    return const_cast<char*>(found);
}

} // namespace bytes
} // namespace nfs::str
