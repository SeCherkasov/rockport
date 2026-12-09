#pragma once

namespace nfs::str {
class LocaleText {
public:
    static int CompareBounded(const char* left, const char* right, unsigned count);
    static int CompareIgnoringCase(const char* left, const char* right);
    static char* FindCharacter(const char* text, int character);
};
}
