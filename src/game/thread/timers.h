#pragma once

#include "game/thread/cooperative_timers.h"

namespace nfs::thread {

// Compatibility for the existing cooperative service callers.
inline void ServiceTimers() { CooperativeTimers::Service(); }

}  // namespace nfs::thread
