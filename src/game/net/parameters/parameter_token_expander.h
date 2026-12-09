#pragma once

namespace nfs::net {

// Expands $NAME$ tokens in a borrowed line using a borrowed parameter text.
// Room retains the existing signed bound on the rewritten line. Replacement
// text is rescanned, and the tail is moved before the answer overwrites a token.
class ParameterTokenExpander {
public:
    static void Expand(char* line, int room, const char* source);
};

}  // namespace nfs::net
