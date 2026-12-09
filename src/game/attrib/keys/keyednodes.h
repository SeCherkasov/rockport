#pragma once

#include "core/original.h"

namespace nfs::attrib {

// 0x006ED0F0: real ECX object, five stack words, RET20, full EAX serial.
// The level entry word is overwritten with the clamped rate. Own FP peak1/net0.
// ECX/EDX/flags are path-dependent physical replies, not additional typed results.
unsigned NFS_THISCALL SpawnKeyedNode_6ed0f0(
    void* self, const unsigned* key_holder, float level, unsigned second,
    float rate, unsigned flags);
using SpawnKeyedNode_6ed0f0Fn = decltype(SpawnKeyedNode_6ed0f0);

}  // namespace nfs::attrib
