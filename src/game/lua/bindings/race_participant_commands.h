#pragma once

namespace nfs::lua {
// Script commands that connect racer records with simulation interfaces.
class RaceParticipantCommands {
public:
    static void AddPlayer(void* object);
    static void KnockoutRacer(void* who);
    __attribute__((noipa, optimize("no-optimize-sibling-calls")))
    static void SetRacerGoal(int position, void* trigger);

    static void KnockoutIncoming(volatile unsigned* original);

private:
    enum class RegistryReadOrder { BaseThenCount, CountThenBase };
    static void* FindSimulable(unsigned handle, RegistryReadOrder order);
    static void AssignRacerName(void* info, void* simulable);
    __attribute__((noipa)) static void SetGoalHeld(unsigned index, void* trigger);
    static void RouteGoal(void* ai, void* trigger);
    static void AnnounceKnockout(void* simulable, volatile unsigned* original);
};
} // namespace nfs::lua
