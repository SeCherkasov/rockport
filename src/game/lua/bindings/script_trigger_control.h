#pragma once

namespace nfs::lua {
// Script-side trigger state, icon visibility and the player's trigger-based start pose.
class ScriptTriggerControl final {
public:
    static void Reset(void* trigger);
    static void ShowIcon(void* trigger);
    static void HideIcon(void* trigger);
    static void SetPlayerStartPosition(void* trigger);

private:
    struct StartPose;
    static void ReadStartPose(void* trigger, StartPose& pose);
    static void* FindPlayerRacer();
};
} // namespace nfs::lua
