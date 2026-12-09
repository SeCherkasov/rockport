#pragma once
namespace nfs::file {
// The null-terminated table and double-null text arena belong to FileSystem.
// Editing retains the original fixed capacities and in-place alias behavior.
class SearchPaths {
public:
    static void Set(const char* text);
    static void Add(const char* text, unsigned char prepend);
    static unsigned char Remove(const char* name);
};
}  // namespace nfs::file
