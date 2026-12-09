#pragma once

namespace nfs::lua {
// Builds the racer grid, commits gameplay notifications and releases its
// temporary road navigator, selected vehicle list and collection handles.
class RaceInitialization {
public:
    static void Initialize(void* object);
    static void InitializeIncoming(volatile unsigned* original);

private:
    struct Session;
    static void Run(void* context);
    static void Unwind(void* context);
    static void ReleaseTransient(void* context);
    static void UnwindSelectedVehicles(void* context);
    static void ReleaseSelectedVehicles(void* context);
    static void ReleaseProbe(void* context);
    static void ResetRace();
    static void AddOpponents(Session& session);
    static void InitializeProbe(Session& session);
    static void SelectVehicles(Session& session);
    static void PlaceRacers(Session& session);
    static void PlaceFromCollection(Session& session, unsigned collection);
    static void PlaceAlongRoad(Session& session);
    static void CreateVehicle(Session& session, void* racer);
    static void CommitGameplay(Session& session);
    static void ReleaseSelections(Session& session);
};
} // namespace nfs::lua
