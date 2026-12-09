#pragma once

namespace nfs::file {

class StorageAlignment {
public:
    // Matches the native mask arithmetic, including unsigned wraparound.
    static unsigned RoundUp(unsigned value, unsigned alignment);
};

}  // namespace nfs::file
