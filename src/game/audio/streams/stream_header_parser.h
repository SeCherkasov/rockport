#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::audio {

// Packed sound-header image consumed by voice and bank setup. Unknown bytes
// retain their original positions; publication uses the original store widths.
struct __attribute__((may_alias)) StreamHeaderImage {
    unsigned char bytes[0xcc];
};
static_assert(sizeof(StreamHeaderImage) == 0xcc);

class StreamHeaderParser {
public:
    // Both native argument cells remain writable during header publication.
    static int Parse(unsigned char** cursor, void* output);
private:
    static int ParseIncoming(volatile unsigned* incoming);
};
} // namespace nfs::audio
