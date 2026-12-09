#pragma once

#include "core/original.h"

namespace nfs::anim {

// Time-table traversal shared by the existing scalar and four-word channel
// samplers. It reads their proven descriptor+C / cached-index10 fields;
// it does not infer a common allocation or merge their distinct layouts.
class KeyframeCursor {
public:
    // ECX channel, one original binary32 time argument, full signed EAX
    // index, RET4. The cached index belongs to the caller and is not stored.
    static int NFS_THISCALL Find(void* channel, float time);
    // Actual F=S-0Ch: EDI atF00, ESI atF04, first-key scratch atF08,
    // original Time atF10. High reply word selects native zero vs INC tail.
    static unsigned long long Run(volatile unsigned* frame, unsigned channel,
                                    int wanted);
private:
    class Walk;
};

}  // namespace nfs::anim
