#pragma once

#include "core/original.h"

namespace nfs::anim {

// Decodes the packed fields described by the table at channel+0x0c.
// The existing channel layout is borrowed, not extended or reinterpreted.
class DescribedFieldDecoder {
public:
    // 0x0049DEF0: ECX channel, source and destination stack arguments, RET8.
    static void NFS_THISCALL Unpack(void* channel,
                                   const unsigned char* source, void* destination);
    static void UnpackFields(const unsigned short* descriptors, int count,
                             const unsigned char* source, void* destination);
private:
    class Unpacking;
};

}  // namespace nfs::anim
