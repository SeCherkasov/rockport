#pragma once

namespace nfs::lua {

// Script requests controlling pursuit availability and the current player's
// pursuit context. This service does not own the manager or alter its policy.
class ScriptPursuitControl {
public:
    static void SetCopsEnabled(unsigned enabled);
    static void ForceStart(int target);
    static void EnterGate(void* unused, const char* zone);
    static void ExitGate(void* unused, const char* unusedZone);
    static void SetHeat(float heat);
    static void NoNewPursuitsOrCops();
    static void ResetCopsForRestart();
    static void PreventPlayerBeingBusted();

private:
    static void SetCopsEnabledIncoming(const volatile unsigned* enabled);
    static void ForceStartIncoming(const volatile unsigned* target);
    static void EnterGateIncoming(const volatile unsigned* zone);
    static void SetHeatIncoming(const volatile unsigned* heatBits);
};
} // namespace nfs::lua
