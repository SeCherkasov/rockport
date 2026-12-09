#pragma once

namespace nfs::lua {
using SourceLabelWord = unsigned __attribute__((may_alias));

// Render the name, file tail, or first source line used in Lua diagnostics.
// Capacity arithmetic follows the original unsigned bits and signed limits.
class ChunkSourceLabel final {
public:
    static void Write(char* output, const char* source, unsigned capacity);
private:
    static void WriteExplicit(char*, const char*, unsigned);
    static void WriteFile(char*, const char*, unsigned);
    static void WriteText(char*, const char*, unsigned);
};
} // namespace nfs::lua
