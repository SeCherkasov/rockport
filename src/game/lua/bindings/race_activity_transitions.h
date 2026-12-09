#pragma once

namespace nfs::race { struct GameplayActivity; struct RaceParameters; }

namespace nfs::lua {
// Script transitions resolve an activity's race before restarting its lifecycle
// or committing its unlock progress to the current career database.
class RaceActivityTransitions final {
public:
    static void Restart(race::GameplayActivity* activity);
    static void Unlock(race::GameplayActivity* activity);
private:
    static void CommitUnlock(race::RaceParameters* parameters);
    static void RefreshPlayerProgress();
};
} // namespace nfs::lua
