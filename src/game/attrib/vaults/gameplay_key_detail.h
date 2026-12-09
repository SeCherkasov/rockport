#pragma once

#include "game/string/string.h"

namespace nfs::attrib::detail {

// Unsigned address comparisons reproduce the empty-name and backward scan.
inline const char* GameplayBaseName(const char* text) {
    const unsigned first = reinterpret_cast<unsigned>(text);
    unsigned scan = first + str::Length(text) - 1u;
    while (scan >= first) {
        const char ch = *reinterpret_cast<const char*>(scan);
        if (ch == '/' || ch == '\\') {
            return reinterpret_cast<const char*>(scan + 1u);
        }
        --scan;
    }
    return text;
}

}  // namespace nfs::attrib::detail
