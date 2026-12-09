#pragma once

namespace nfs::file {
struct RawBlockArguments;

// Construction and tag/version recognition for the sixteen-byte packed format.
class PackedBlock {
public:
    static unsigned WriteRaw(const void* source, unsigned bytes, void* destination);
    static unsigned WriteRawIncoming(volatile RawBlockArguments& incoming);
    static int IsRecognized(const void* header);
};
} // namespace nfs::file
