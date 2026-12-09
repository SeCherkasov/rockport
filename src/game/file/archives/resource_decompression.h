#pragma once

namespace nfs::file {
class ResourceDecompressor {
public:
    // Reconstructs overlapping resource chunks in place, from last to first.
    static void Decode(unsigned char* resource, int decodedLimit);
};
}
