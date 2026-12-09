#include "core/hook.h"
#include "core/original.h"

// A two-byte copy in the decoder band next to TakeSamples_828976
// (audio/decodertake.cpp), byte-swapped on request. No direct callers.

namespace nfs::audio {

// 0x00828952, 36 bytes. With `swap` (a byte) equal to 1 the two bytes of
// `source` land in `target` in reverse order, otherwise as they are. Answers
// the byte written last in al. Cdecl, bare `ret`.
unsigned char CopyPair_828952(unsigned char swap, unsigned char* target,
                              const unsigned char* source) {
    unsigned char last;
    if (swap == 1) {
        target[0] = source[1];
        last = source[0];
    } else {
        target[0] = source[0];
        last = source[1];
    }
    target[1] = last;
    return last;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00828952, nfs::audio::CopyPair_828952);
NFS_DIAGNOSTIC_CODE(0x00828952, nfs::audio::CopyPair_828952);
