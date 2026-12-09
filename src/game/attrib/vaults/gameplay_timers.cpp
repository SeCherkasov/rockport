#include "game/attrib/vaults/gameplay_timers.h"
#if !defined(__x86_64__)
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/string/string.h"

#include <cstring>
#endif

namespace nfs::attrib {

void UpdateGameplayTimers(race::EventTimer* timers, unsigned count, float step,
                          const race::EventTimerNotificationTarget& target) {
    for (unsigned index = 0; index != count; ++index) {
        timers[index].Update(step, target);
    }
}

#if !defined(__x86_64__)
void GameplayManager::ResetTimers() {
    for (auto& timer : timers) {
        timer.Initialize();
    }
}

void GameplayManager::UpdateTimers(float step) {
    UpdateGameplayTimers(timers, 8, step,
                         race::EventTimer::LegacyNotificationTarget());
}

void GameplayManager::LoadTimers(const race::SavedEventTimer* source,
                                 unsigned count) {
    if (count == 0) {
        return;
    }
    // The original accepts the caller's count without clamping it to eight.
    // Integer cursors retain its byte stride even for malformed saved counts.
    unsigned from = reinterpret_cast<unsigned>(source);
    unsigned to = reinterpret_cast<unsigned>(timers);
    while (count != 0) {
        reinterpret_cast<race::EventTimer*>(to)->Load(
            *reinterpret_cast<const race::SavedEventTimer*>(from));
        from += sizeof(race::SavedEventTimer);
        to += sizeof(race::EventTimer);
        --count;
    }
}

unsigned GameplayManager::SaveTimers(race::SavedEventTimer* destination) const {
    for (const auto& timer : timers) {
        timer.Save(*destination++);
    }
    return 8;
}

bool GameplayManager::SetTimer(const char* name, unsigned periodBits) {
    const unsigned hash = str::Hash(name);
    for (auto& timer : timers) {
        if (timer.nameHash == hash) {
            std::memcpy(&timer.period, &periodBits, sizeof(periodBits));
            timer.elapsed = 0.0f;
            timer.active = 1;
            return true;
        }
    }
    for (auto& timer : timers) {
        if (timer.active == 0) {
            str::CopyBounded(timer.name, name, 0x13);
            timer.nameHash = str::Hash(timer.name);
            std::memcpy(&timer.period, &periodBits, sizeof(periodBits));
            timer.elapsed = 0.0f;
            timer.active = 1;
            return true;
        }
    }
    return false;
}

unsigned GameplayManager::KillTimer(const char* name) {
    const unsigned hash = str::Hash(name);
    for (auto& timer : timers) {
        if (timer.nameHash == hash) {
            timer.active = 0;
            timer.elapsed = 0.0f;
            break;
        }
    }
    return hash;
}
#endif

}  // namespace nfs::attrib
