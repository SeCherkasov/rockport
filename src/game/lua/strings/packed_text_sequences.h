#pragma once

namespace nfs::lua {
struct InternedString;

// Operations on NUL-separated string bytes and NULL-terminated name tables.
class PackedTextSequences {
public:
    // Compares second against first, retaining the provider's complete reply.
    static int Compare(const InternedString* first, const InternedString* second);
    static int FindName(const char* name, const char* const* names);
};
}  // namespace nfs::lua
