#pragma once
#include "core/original.h"

namespace nfs::audio {

// Cached sound-selection functions: dispatch once, bind on a negative result,
// and retry the same callback-visible parameter packet exactly once.
class SoundSelection {
public:
    // Argument homes are EAX, EDX, ECX; packets store EAX, ECX, EDX.
    // Full signed EAX from the final dispatch is returned, with native RET0.
    static int NFS_REGPARM3 Start(unsigned eaxWord, unsigned edxWord, unsigned ecxWord);
    static int NFS_REGPARM3 Blacklist(unsigned eaxWord, unsigned edxWord, unsigned ecxWord);
    static int NFS_REGPARM3 End(unsigned eaxWord, unsigned edxWord, unsigned ecxWord);
    // SoundFX_Select has only two packet words; incoming EDX is unused.
    static int NFS_REGPARM3 SoundEffect(unsigned eaxWord, unsigned unusedEdx, unsigned ecxWord);
};

} // namespace nfs::audio
