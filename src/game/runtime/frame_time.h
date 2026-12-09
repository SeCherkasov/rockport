#pragma once

#include "core/original.h"

namespace nfs::game {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern int elapsedFrameTicks __asm__("elapsedFrameTicks");
extern unsigned gameFrameNumber __asm__("gameFrameNumber");
extern float elapsedFrameSeconds __asm__("elapsedFrameSeconds");
#endif

[[gnu::always_inline]] inline int& ElapsedFrameTicks() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return elapsedFrameTicks;
#else
    return *reinterpret_cast<int*>(NFS_DATA(0x0092595cu));
#endif
}

[[gnu::always_inline]] inline unsigned& GameFrameNumber() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return gameFrameNumber;
#else
    return *reinterpret_cast<unsigned*>(NFS_DATA(0x00925968u));
#endif
}

[[gnu::always_inline]] inline float& ElapsedFrameSeconds() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return elapsedFrameSeconds;
#else
    return *reinterpret_cast<float*>(NFS_DATA(0x009259bcu));
#endif
}

// The legacy 50/60 Hz timing selector also determines UI and movie sizes.
unsigned ReadVideoTimingMode();

// Prepare elapsed frame ticks, preserving replay/capture and carried time.
void PrepareFrameTime(float step);

}  // namespace nfs::game
