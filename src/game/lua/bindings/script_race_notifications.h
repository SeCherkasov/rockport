#pragma once

namespace nfs::lua {
// Completes the script-side notification lifecycle on the gameplay channel.
class ScriptRaceNotifications final {
public:
    static void Finished(void* instance);
    static void Placement(void* instance, void* racer, unsigned place);
    static void PlacementIncoming(volatile unsigned* arguments);
};
} // namespace nfs::lua
