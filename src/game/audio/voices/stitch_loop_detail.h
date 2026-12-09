#pragma once
#include "game/audio/voices/stitch_loop.h"
#include "game/audio/voices/stitch_wrapper_detail.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/instances/default_value.h"
#include "core/hook.h"
#include "core/opaque.h"

namespace nfs::memory { void* NFS_THISCALL TakeChunks_465fd0(void*, int, void**); }
namespace nfs::stl { void* NFS_THISCALL RingNodeAt_45d380(void*, unsigned); }
namespace nfs::audio::loopdetail {
using stitchdetail::At;
using stitchdetail::Global;
using stitchdetail::Word;
inline unsigned char Byte(const void* base, unsigned offset) {
    unsigned char value;
    asm volatile("movb (%[base],%[offset]),%[value]"
        : [value] "=q"(value) : [base] "r"(base), [offset] "r"(offset) : "memory");
    return value;
}
// A table is captured before PUSH1, while the target word is read with that
// argument present. Both the destructor and retire stage use this interval.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
static void DeleteVoice(void* voice) {
    asm volatile("mov %[voice],%%ecx\n\tmov (%%ecx),%%eax\n\t"
                 "push $1\n\tcall *(%%eax)"
        : : [voice] "m"(voice)
        : "eax", "ecx", "edx", "memory", "cc",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}
