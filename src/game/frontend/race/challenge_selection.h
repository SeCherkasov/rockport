#pragma once

namespace nfs::race {
struct RaceParameters;
}

namespace nfs::frontend::challenge_selection {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern race::RaceParameters* volatile pendingEvent __asm__("challenge_pending_event");
#endif

// The row callback publishes a borrowed database entry before the screen
// handles Accept. Opening a new screen clears the pending entry.
inline race::RaceParameters* volatile& PendingEvent() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return pendingEvent;
#else
    return *reinterpret_cast<race::RaceParameters* volatile*>(0x009b9e7cu);
#endif
}

} // namespace nfs::frontend::challenge_selection
