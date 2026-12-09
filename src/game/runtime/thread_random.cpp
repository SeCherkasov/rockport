#include "game/runtime/thread_random.h"
#if defined(__i386__)
#include "game/runtime/thread_record.h"
#include "core/hook.h"
#endif

namespace nfs::runtime {
int ThreadRandom::Next() {
#if defined(__i386__)
    volatile ThreadRecord& thread = *ThreadRecord::Current();
    volatile unsigned& seed = thread.randomSeed;
#else
    // ThreadRecord::InitializeDefaults (0x007CD0E0) starts every seed at one.
    static thread_local unsigned threadSeed = 1;
    volatile unsigned& seed = threadSeed;
#endif
    const unsigned next = seed * 0x343fdu + 0x269ec3u;
    seed = next;
    return static_cast<int>((seed >> 16) & 0x7fffu);
}
} // namespace nfs::runtime

#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x007cbf90, nfs::runtime::ThreadRandom::Next);

#endif
