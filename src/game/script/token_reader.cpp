#include "game/script/speedscript.h"
#include "core/hook.h"

namespace nfs::script {

// One invocation owns only its scan position. All text/counters remain borrowed.
struct SpeedScript::TokenRead {
    char* const result;
    const char* const base;
    const int limit;
    int* const at;
    int* const line;
    int pos;

    bool SkipSeparators();
    void CopyWord();
};

// Each newline updates the borrowed line counter directly.
// A comment ends only at newline; CR and unchecked slash lookahead stay literal.
bool SpeedScript::TokenRead::SkipSeparators() {
    bool in_comment = false;

    for (;;) {
        if (pos >= limit) {
            *at = pos;
            return false;
        }

        char here = base[pos];
        if (here == '\r') {
            ++pos;
            if (pos >= limit) {
                *at = pos;
                return false;
            }
            here = base[pos];
        }

        if (here == '\0') {
            *at = pos;
            return false;
        }

        if (here == '\n') {
            ++*line;
            in_comment = false;
            ++pos;
            continue;
        }

        if (in_comment) {
            ++pos;
            continue;
        }

        if (here == '/') {
            if (base[pos + 1] != '/') {
                break;
            }
            in_comment = true;
            ++pos;
            continue;
        }

        if (here == ' ' || here == '\t' || here == '=' || here == ',' ||
            here == '\r') {
            ++pos;
            continue;
        }

        break;
    }
    return true;
}

// Quoted separators are copied; doubled quotes emit one byte. Unclosed quotes
// consume the remaining input. Publish NUL before the held position through at.
void SpeedScript::TokenRead::CopyWord() {
    bool in_quotes = false;
    int length = 0;

    for (;;) {
        const char here = base[pos];
        if (here == '\0') {
            break;
        }

        if (!in_quotes) {
            if (here == ' ' || here == '\n' || here == '\t' || here == '=' ||
                here == ',' || here == '\r') {
                break;
            }
        }

        if (here == '"') {
            if (in_quotes && base[pos + 1] == '"') {
                result[length] = '"';
                ++length;
                ++pos;
            } else {
                in_quotes = !in_quotes;
            }
        } else {
            result[length] = here;
            ++length;
        }

        ++pos;
        if (pos >= limit) {
            break;
        }
    }

    result[length] = '\0';
    *at = pos;
}

// 0x00461C20: native ECX is unused; five stack words, bool AL, RET0x14.
__attribute__((force_align_arg_pointer))
bool NFS_THISCALL SpeedScript::ReadNextToken(
    void* /*self*/, char* result, const char* base, int limit, int* at, int* line) {
    TokenRead token{result, base, limit, at, line, *at};
    if (!token.SkipSeparators()) {
        return false;
    }
    token.CopyWord();
    return true;
}

}  // namespace nfs::script

NFS_BIND_CODE(0x00461c20, nfs::script::SpeedScript::ReadNextToken);
NFS_DIAGNOSTIC_CODE(0x00461c20, nfs::script::SpeedScript::ReadNextToken);
