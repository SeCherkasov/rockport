#pragma once

namespace nfs::str {
// Game substring searches retain their distinct empty/null-pattern behavior.
const char* FindSubstring(const char* text, const char* pattern);
inline char* FindSubstring(char* text, const char* pattern) {
    return const_cast<char*>(FindSubstring(static_cast<const char*>(text), pattern));
}
char* FindSubstringIgnoringCase(char* text, const char* pattern);
namespace bytes {
// The terminator is a candidate for FindLast.
char* FindLast(const char* text, int character);
}
} // namespace nfs::str
