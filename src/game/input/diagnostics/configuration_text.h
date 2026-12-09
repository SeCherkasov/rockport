#pragma once

namespace nfs::input {

class ConfigurationText {
public:
    static int CommonPrefix(const signed char* first, const signed char* second);

    // Copies one byte beyond the selected character count, then writes another
    // terminator. The caller must provide that extra storage, even on truncation.
    static void CopyLower(const char* source, char* destination, unsigned capacity);

    // A null text resumes the cursor in the current runtime thread record.
    static char* NextToken(char* text, const char* separators);

private:
    friend char* NextToken_85d930(char* text, const char* separators);
    static char* NextTokenFromArgument(char*& text, const char* separators);
};

}  // namespace nfs::input
