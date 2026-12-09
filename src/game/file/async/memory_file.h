#pragma once

namespace nfs::file {
// Whole-file allocation, queued transfer and resident-image completion.
class MemoryFile {
public:
    static void* Load(const char* name);
    // Preserve the native raw EAX; the publication provider declares no result.
    static unsigned Complete(void* image);
};
} // namespace nfs::file
