#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {

// One device draw-history table. The separate head label is not part of an overlay.
class DeviceDrawHistory final {
public:
    struct Entry {
        volatile unsigned short value;
        volatile unsigned short tag;
    };
    static volatile Entry& AtByteOffset(unsigned offset);
    static volatile unsigned& Head();

    static short DrawUnrepeated(int range, int tag);

    static int Find(unsigned value, int depth, unsigned tag);
    static void Remember(unsigned value, unsigned tag);
    static void NFS_REGPARM3 RememberEntry(int, int, unsigned value, unsigned tag);

private:
    static unsigned DrawCandidate(int range);
    static int FindDrawDepth(unsigned candidate, int tag, int depth, unsigned head);
    static void PublishDraw(unsigned head, unsigned selected, int tag);

    typedef unsigned short StackTagWord __attribute__((may_alias));
    static void RememberIncoming(unsigned value, const volatile StackTagWord* tag)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(sizeof(DeviceDrawHistory::Entry) == 4);
static_assert(offsetof(DeviceDrawHistory::Entry, tag) == 2);

} // namespace nfs::audio
