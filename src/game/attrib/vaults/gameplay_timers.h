#pragma once

#include "game/race/events/event_timer.h"

namespace nfs::attrib {

// Native timer storage is independent of the rest of GameplayManager's x86
// runtime layout. Each notification is consumed before the next timer runs.
void UpdateGameplayTimers(race::EventTimer* timers, unsigned count, float step,
                          const race::EventTimerNotificationTarget& target);

} // namespace nfs::attrib
